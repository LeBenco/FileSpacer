#include "CreateItemWindow.h"
#include "FolderWindow.h"
#include "FolderIdentity.h"
#include "ClosedWindows.h"
#include "ProcessLifetime.h"
#include "Settings.h"
#include "WindowPlacement.h"
#include "ShellUtils.h"
#include <ctime>
#include <algorithm>
#include <vector>
#include "UIStrings.h"
#include <Shlguid.h>
#include <shlobj.h>
#include <shellapi.h>
#include <sherrors.h>
#include <strsafe.h>
#include <propkey.h>
#include <atomic>
#include <memory>
#include <utility>

namespace filespacer {

// Initialize only on a thread that opens folders, never on a late Shell worker
// starting while the static runtime is already shutting down.
static std::vector<std::wstring> &pendingOpens() {
    static thread_local std::vector<std::wstring> opens;
    return opens;
}

// Serialize lookup + publication, not the lifetime or loading of the folder view.
class FolderOpenLock {
public:
    explicit FolderOpenLock(const std::wstring &property) {
        std::wstring name = L"Local\\" + property + L".Open";
        mutex = CreateMutexW(nullptr, FALSE, name.c_str());
        if (!mutex)
            return;
        pendingOpens().push_back(property);
        registered = true;
        DWORD wait = WaitForSingleObject(mutex, 0);
        if (wait == WAIT_OBJECT_0 || wait == WAIT_ABANDONED) {
            acquired = true;
        } else if (wait == WAIT_TIMEOUT) {
            // Keep STA COM/window messages running while another process creates the window.
            DWORD index = MAXDWORD;
            SetLastError(ERROR_SUCCESS);
            HRESULT hr = CoWaitForMultipleHandles(
                COWAIT_DISPATCH_CALLS | COWAIT_DISPATCH_WINDOW_MESSAGES,
                10000, 1, &mutex, &index);
            acquired = SUCCEEDED(hr) && (index == 0 || index == WAIT_ABANDONED_0);
        }
    }
    ~FolderOpenLock() {
        if (acquired)
            ReleaseMutex(mutex);
        if (mutex)
            CloseHandle(mutex);
        if (registered)
            pendingOpens().pop_back();
    }
    explicit operator bool() const { return acquired; }
    FolderOpenLock(const FolderOpenLock &) = delete;
    FolderOpenLock &operator=(const FolderOpenLock &) = delete;
private:
    HANDLE mutex = nullptr;
    bool acquired = false;
    bool registered = false;
};

struct FolderWindowSearch {
    const std::wstring &property;
    HWND window = nullptr;
};

static BOOL CALLBACK findFolderWindow(HWND window, LPARAM data) {
    auto &search = *reinterpret_cast<FolderWindowSearch *>(data);
    wchar_t className[64] = {};
    if (GetClassNameW(window, className, ARRAYSIZE(className))
            && lstrcmpW(className, L"FileSpacer Item Window") == 0
            // A /test process and an ordinary one never find each other's windows.
            && (GetPropW(window, L"FileSpacer.PlacementTest") != nullptr) == settings::testMode
            && GetPropW(window, search.property.c_str())) {
        search.window = window;
        SetLastError(ERROR_SUCCESS);
        return FALSE;
    }
    return TRUE;
}

bool canReopenClosedWindow(const ClosedWindow &window) {
    if (!window.sequence || window.key.empty()) return false;
    // The stored key is the ASCII property published by the spatial window.
    const std::wstring property(window.key.begin(), window.key.end());
    FolderWindowSearch search{property};
    return EnumWindows(findFolderWindow, reinterpret_cast<LPARAM>(&search))
        && !search.window;
}

bool isFolderAccessFailure(HRESULT result) {
    return FAILED(result) && result != E_ABORT && result != E_OUTOFMEMORY
        && result != E_INVALIDARG && result != E_NOINTERFACE && result != E_NOTIMPL
        && result != HRESULT_FROM_WIN32(ERROR_CANCELLED)
        && result != HRESULT_FROM_WIN32(ERROR_OPERATION_ABORTED)
        && result != HRESULT_FROM_WIN32(ERROR_NOT_SAME_DEVICE)
        && result != COPYENGINE_E_USER_CANCELLED;
}

static void recordFolderPropertyFailure(const std::wstring &property) {
    if (property.empty()) return; // No heuristic lookup of an unavailable local identity.
    const std::string key = folderStateKey(property);
    auto store = folderStateStore();
    bool expired = false;
    if (!store || !store->recordAccess(key, false, static_cast<int64_t>(std::time(nullptr)), &expired)) {
        reportFolderStateError(nullptr);
    } else if (expired) {
        // A different process can still have this folder open. Its delayed close must not
        // recreate an expired row; a subsequent successful access can create a new one.
        FolderWindowSearch search{property};
        EnumWindows(findFolderWindow, reinterpret_cast<LPARAM>(&search));
        if (search.window) ItemWindow::expireFolderState(search.window);
    }
}

void recordFolderPathFailure(const wchar_t *path, HRESULT result) {
    if (path && *path && isFolderAccessFailure(result))
        recordFolderPropertyFailure(folderWindowProperty(getPathFolderIdentity(path)));
}

std::wstring driveErrorMessage(const std::wstring &root, HRESULT result) {
    if (root.empty() || SUCCEEDED(result) || result == HRESULT_FROM_WIN32(ERROR_CANCELLED)) return {};
    if (result == HRESULT_FROM_WIN32(ERROR_NOT_SAME_DEVICE))
        return formatString(IDS_DRIVE_CHANGED, root.c_str()).get();
    const DWORD code = HRESULT_FACILITY(result) == FACILITY_WIN32 ? HRESULT_CODE(result) : static_cast<DWORD>(result);
    return formatString(IDS_DRIVE_UNAVAILABLE, root.c_str(), code, getErrorMessage(code).get()).get();
}

void recordFolderItemFailure(IShellItem *item, HRESULT result) {
    if (!item || !isFolderAccessFailure(result)) return;
    CComHeapPtr<wchar_t> path;
    if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)))
        recordFolderPathFailure(path, result);
}

static bool isControlPanelFolder(IShellItem *item) {
    SFGAOF attributes = 0;
    if (SUCCEEDED(item->GetAttributes(SFGAO_FILESYSTEM, &attributes))
            && (attributes & SFGAO_FILESYSTEM))
        return false;
    CComPtr<IShellItem> known;
    int order = 1;
    if (SUCCEEDED(SHGetKnownFolderItem(FOLDERID_ControlPanelFolder, KF_FLAG_DEFAULT,
            nullptr, IID_PPV_ARGS(&known)))
            && item->Compare(known, SICHINT_CANONICAL, &order) == S_OK && order == 0)
        return true;
    // Public Control Panel namespace identities, also used by Microsoft's
    // Wireless User Interface APIs examples. Compare Shell items, not labels
    // or PIDL internals; do not treat individual applets as the panel root.
    const wchar_t *aliases[] = {L"::{26EE0668-A00A-44D7-9371-BEB064C98683}",
        L"::{21EC2020-3AEA-1069-A2DD-08002B30309D}"};
    for (const auto name : aliases) {
        CComPtr<IShellItem> panel;
        if (SUCCEEDED(SHCreateItemFromParsingName(name, nullptr, IID_PPV_ARGS(&panel)))
                && item->Compare(panel, SICHINT_CANONICAL, &order) == S_OK && order == 0)
            return true;
    }
    return false;
}

HRESULT prepareFolderOpen(IShellItem *item, FolderOpenPreparation *prepared, const std::atomic_bool *cancel) {
    const auto cancelled = [cancel] { return cancel && cancel->load(); };
    if (cancelled()) return E_ABORT;
    prepared->driveRoot = driveRootPath(item);
    // Binding a drive to IShellLink can contact the server. Skip that bind
    // for filesystem folders the Shell explicitly identifies as non-links.
    const SFGAOF folder = SFGAO_FILESYSTEM | SFGAO_FOLDER;
    SFGAOF attributes = 0;
    const bool plainFolder = !prepared->driveRoot.empty()
        || (SUCCEEDED(item->GetAttributes(folder | SFGAO_LINK, &attributes))
            && (attributes & (folder | SFGAO_LINK)) == folder);
    if (cancelled()) return E_ABORT;
    CComPtr<IShellItem> resolved = plainFolder ? CComPtr<IShellItem>(item) : resolveLink(item);
    if (!resolved) return E_FAIL;
    if (cancelled()) return E_ABORT;
    if (resolved != item) prepared->driveRoot = driveRootPath(resolved);
    HRESULT result = resolved->GetAttributes(SFGAO_FOLDER, &prepared->attributes);
    if (SUCCEEDED(result) && !prepared->driveRoot.empty() && !(prepared->attributes & SFGAO_FOLDER))
        result = HRESULT_FROM_WIN32(ERROR_INVALID_DRIVE);
    prepared->accessResult = result;
    if (FAILED(result)) {
        CComHeapPtr<wchar_t> path;
        if (!cancelled() && SUCCEEDED(resolved->GetDisplayName(SIGDN_FILESYSPATH, &path))) prepared->failurePath = path;
        return result;
    }
    if (cancelled()) return E_ABORT;
    if (prepared->attributes & SFGAO_FOLDER) {
        prepared->controlPanel = isControlPanelFolder(resolved);
        if (cancelled()) return E_ABORT;
        if (!prepared->controlPanel) {
            prepared->identity = getFolderIdentity(resolved);
            if (prepared->identity.empty()) {
                if (prepared->driveRoot.empty()) return E_FAIL;
                prepared->accessResult = HRESULT_FROM_WIN32(ERROR_INVALID_DRIVE);
                return prepared->accessResult;
            }
        }
    }
    if (cancelled()) return E_ABORT;
    CComHeapPtr<ITEMIDLIST> id;
    result = SHGetIDListFromObject(resolved, &id);
    if (SUCCEEDED(result)) prepared->item = std::shared_ptr<ITEMIDLIST>(id.Detach(), &CoTaskMemFree);
    return result;
}

namespace {
const wchar_t OPEN_COMPLETION_CLASS[] = L"FileSpacer Folder Open Completion";
const wchar_t OPEN_REQUEST_PROPERTY[] = L"FileSpacer.CurrentFolderOpen";
HWND openCompletionWindow = nullptr;
std::unique_ptr<void, decltype(&CloseHandle)> openCompletionSignal(nullptr, &CloseHandle);
UINT openReadyMessage = 0, nextOpenToken = 0;
unsigned runningOpens = 0;
struct OpenWork {
    SRWLOCK lock = SRWLOCK_INIT;
    HWND receiver = nullptr;
    HANDLE signal = nullptr; // Borrowed, invalidated under lock before teardown.
    UINT token = 0;
    std::shared_ptr<std::atomic_bool> cancelled;
    std::atomic_bool ready{false};
    std::wstring path, failureProperty, reopeningProperty;
    std::shared_ptr<ITEMIDLIST> original;
    std::shared_ptr<ITEMIDLIST> relativeTo;
    bool relativePath = false;
    bool parent = false;
    FolderOpenPreparation prepared;
    HRESULT result = S_OK;
    bool parseFailed = false;
    explicit OpenWork(std::shared_ptr<std::atomic_bool> cancellation)
        : cancelled(cancellation ? std::move(cancellation) : std::make_shared<std::atomic_bool>(false)) {}
};
struct PendingOpen {
    std::shared_ptr<OpenWork> work;
    FolderOpenOptions options;
    FolderOpenCompletion completion; // UI-only: never retained by OpenWork.
    LONG_PTR ownerIdentity = 0;
    bool started = false, holdsProcess = true;
    PendingOpen() { lockProcess(); }
    ~PendingOpen() {
        if (options.navigation && options.owner && work
                && GetPropW(options.owner, OPEN_REQUEST_PROPERTY) == work.get())
            RemovePropW(options.owner, OPEN_REQUEST_PROPERTY);
        if (holdsProcess) unlockProcess();
    }
};
std::vector<std::unique_ptr<PendingOpen>> folderOpens; // Main STA only.

void publishOpenResult(OpenWork &work) {
    AcquireSRWLockExclusive(&work.lock);
    work.ready.store(true, std::memory_order_release);
    if (work.receiver) {
        SetEvent(work.signal);
        PostMessageW(work.receiver, openReadyMessage, work.token, 0);
    }
    ReleaseSRWLockExclusive(&work.lock);
}

DWORD WINAPI prepareFolderOpenJob(void *parameter) {
    const std::unique_ptr<std::shared_ptr<OpenWork>> argument(static_cast<std::shared_ptr<OpenWork> *>(parameter));
    const auto work = *argument;
    try {
        StaApartment apartment;
        work->result = apartment.status();
        if (SUCCEEDED(work->result) && !work->cancelled->load()) {
            CComPtr<IShellItem> item;
            if (work->relativePath) {
                CComPtr<IShellItem> parent;
                work->result = work->relativeTo ? SHCreateItemFromIDList(work->relativeTo.get(), IID_PPV_ARGS(&parent)) : E_INVALIDARG;
                if (SUCCEEDED(work->result)) work->result = SHCreateItemFromRelativeName(parent, work->path.c_str(), nullptr, IID_PPV_ARGS(&item));
            } else {
                work->result = work->original
                    ? SHCreateItemFromIDList(work->original.get(), IID_PPV_ARGS(&item))
                    : SHCreateItemFromParsingName(work->path.c_str(), nullptr, IID_PPV_ARGS(&item));
            }
            work->parseFailed = FAILED(work->result);
            if (SUCCEEDED(work->result) && work->parent && !work->cancelled->load()) {
                CComPtr<IShellItem> parent;
                work->result = item->GetParent(&parent);
                if (SUCCEEDED(work->result)) { item = parent; work->original.reset(); }
            }
            if (SUCCEEDED(work->result) && !work->cancelled->load()) {
                if (!work->original) {
                    CComHeapPtr<ITEMIDLIST> id;
                    work->result = SHGetIDListFromObject(item, &id);
                    if (SUCCEEDED(work->result)) work->original = std::shared_ptr<ITEMIDLIST>(id.Detach(), &CoTaskMemFree);
                }
                if (SUCCEEDED(work->result)) work->result = prepareFolderOpen(item, &work->prepared, work->cancelled.get());
                auto &prepared = work->prepared;
                if (SUCCEEDED(work->result) && !prepared.driveRoot.empty() && !work->cancelled->load()) {
                    const auto property = folderWindowProperty(prepared.identity);
                    if (!work->reopeningProperty.empty() && property != work->reopeningProperty)
                        work->result = HRESULT_FROM_WIN32(ERROR_NOT_SAME_DEVICE);
                    else if (prepared.identity.compare(0, 7, L"path:\\\\") == 0) {
                        const DWORD error = validateNetworkRoot(prepared.driveRoot.c_str(), property);
                        work->result = prepared.accessResult = HRESULT_FROM_WIN32(error);
                    }
                }
            }
            // Mapping lookup can itself wait on a provider. The UI only records the key.
            if (!work->cancelled->load() && isFolderAccessFailure(work->result)
                    && (work->parseFailed || FAILED(work->prepared.accessResult))) {
                const auto &prepared = work->prepared;
                const auto &path = prepared.failurePath.empty() ? work->path : prepared.failurePath;
                work->failureProperty = !prepared.identity.empty() ? folderWindowProperty(prepared.identity)
                    : folderWindowProperty(getPathFolderIdentity(path.c_str()));
            }
        }
    } catch (const std::bad_alloc &) { work->result = E_OUTOFMEMORY; }
    catch (...) { work->result = E_FAIL; }
    publishOpenResult(*work);
    return 0;
}

void startQueuedOpens() {
    for (const auto &pending : folderOpens) {
        if (runningOpens >= 4) break;
        if (pending->started || pending->work->ready.load()) continue;
        if (pending->work->cancelled->load()) {
            pending->work->result = HRESULT_FROM_WIN32(ERROR_CANCELLED);
            publishOpenResult(*pending->work);
            continue;
        }
        pending->started = true;
        ++runningOpens;
        auto argument = new std::shared_ptr<OpenWork>(pending->work);
        if (!SHCreateThread(prepareFolderOpenJob, argument, 0, nullptr)) {
            const DWORD error = GetLastError();
            delete argument;
            pending->work->result = HRESULT_FROM_WIN32(error);
            publishOpenResult(*pending->work);
        }
    }
}

LRESULT CALLBACK folderOpenProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message != openReadyMessage) return DefWindowProcW(window, message, wParam, lParam);
    const auto found = std::find_if(folderOpens.begin(), folderOpens.end(), [wParam](const std::unique_ptr<PendingOpen> &pending) {
        return pending->work->token == wParam;
    });
    if (found == folderOpens.end() || !(*found)->work->ready.load(std::memory_order_acquire)) return 0;
    // The worker publishes ready before signalling under this lock. Wait for it
    // and withdraw the borrowed endpoints before this entry leaves teardown's reach.
    AcquireSRWLockExclusive(&(*found)->work->lock);
    (*found)->work->receiver = nullptr;
    (*found)->work->signal = nullptr;
    ReleaseSRWLockExclusive(&(*found)->work->lock);
    auto pending = std::move(*found);
    folderOpens.erase(found);
    if (pending->started) --runningOpens;
    startQueuedOpens();
    const auto work = pending->work;
    if (work->cancelled->load()) return 0;
    const auto &options = pending->options;
    const auto current = [&] {
        return !work->cancelled->load() && (!options.owner || (IsWindow(options.owner)
            && GetWindowLongPtrW(options.owner, GWLP_USERDATA) == pending->ownerIdentity))
            && (!options.navigation || GetPropW(options.owner, OPEN_REQUEST_PROPERTY) == work.get());
    };
    const bool ownerValid = current();
    FolderOpenResult opened = FolderOpenResult::Failed;
    HRESULT result = ownerValid && !isProcessQuitRequested() ? work->result : HRESULT_FROM_WIN32(ERROR_CANCELLED);
    const auto &root = work->prepared.driveRoot.empty() && isDriveRoot(work->path.c_str())
        ? work->path : work->prepared.driveRoot;
    if (FAILED(result)) {
        if (!work->failureProperty.empty() && isFolderAccessFailure(result))
            recordFolderPropertyFailure(work->failureProperty);
        if (work->parseFailed && options.retryPath && root.empty() && ownerValid && !isProcessQuitRequested()) {
            const int choice = MessageBoxW(options.owner, formatString(IDS_CANT_FIND_ITEM, work->path.c_str()).get(),
                getString(IDS_ERROR_CAPTION), MB_CANCELTRYCONTINUE | MB_ICONERROR);
            if (!current() || isProcessQuitRequested()) {
                if (pending->completion) pending->completion(FolderOpenResult::Failed, HRESULT_FROM_WIN32(ERROR_CANCELLED), {});
                return 0;
            }
            if (choice == IDTRYAGAIN) {
                requestFolderOpen(nullptr, work->path.c_str(), options, std::move(pending->completion));
                return 0;
            }
            if (choice == IDCONTINUE) {
                CComPtr<IShellItem> desktop;
                if (checkHR(SHGetKnownFolderItem(FOLDERID_Desktop, KF_FLAG_DEFAULT, nullptr, IID_PPV_ARGS(&desktop)))) {
                    requestFolderOpen(desktop, nullptr, options, std::move(pending->completion));
                    return 0;
                }
            }
        }
    } else {
        CComPtr<IShellItem> item;
        result = SHCreateItemFromIDList(work->prepared.item.get(), IID_PPV_ARGS(&item));
        // A filesystem PIDL can bind a replacement at the same path while this
        // result waits. Never publish that folder under the prepared NTFS key.
        // Keep this final identity check on the publication STA, like lookup.
        if (SUCCEEDED(result) && work->prepared.identity.compare(0, 5, L"ntfs:") == 0
                && getFolderIdentity(item) != work->prepared.identity)
            result = HRESULT_FROM_WIN32(ERROR_CANCELLED);
        if (SUCCEEDED(result) && (!current() || isProcessQuitRequested())) result = HRESULT_FROM_WIN32(ERROR_CANCELLED);
        if (SUCCEEDED(result)) {
            if (work->prepared.attributes & SFGAO_FOLDER) {
                const std::wstring property = folderWindowProperty(work->prepared.identity);
                const bool sourceTarget = options.owner && !property.empty() && GetPropW(options.owner, property.c_str());
                CComPtr<ItemWindow> created;
                opened = openFolderWindow(item, options.monitor, options.showCmd,
                    options.restore ? &options.reopening : nullptr, options.closeSource ? options.owner : nullptr,
                    IsRectEmpty(&options.origin) ? nullptr : &options.origin, &work->prepared,
                    options.onTemporaryWindow ? std::addressof(created) : nullptr);
                if (created) options.onTemporaryWindow(created);
                if (sourceTarget && opened == FolderOpenResult::Activated) opened = FolderOpenResult::ActivatedSource;
            } else {
                CComPtr<IShellItem> original;
                result = options.foldersOnly ? HRESULT_FROM_WIN32(ERROR_DIRECTORY)
                    : SHCreateItemFromIDList(work->original.get(), IID_PPV_ARGS(&original));
                if (SUCCEEDED(result) && invokeDefaultVerb(original, options.owner, options.showCmd))
                    opened = FolderOpenResult::OpenedExternally;
            }
        }
    }
    if (!current() || isProcessQuitRequested()) result = HRESULT_FROM_WIN32(ERROR_CANCELLED);
    if (opened == FolderOpenResult::Failed && SUCCEEDED(result)) result = E_FAIL;
    const auto detail = driveErrorMessage(root, result);
    if (pending->completion) pending->completion(opened, result, detail);
    else if (!detail.empty())
        MessageBoxW(options.owner, detail.c_str(), getString(IDS_ERROR_CAPTION), MB_OK | MB_ICONERROR);
    if (options.closeSource && (opened == FolderOpenResult::Created || opened == FolderOpenResult::Activated)
            && (!options.navigation || GetPropW(options.owner, OPEN_REQUEST_PROPERTY) == work.get())
            && IsWindow(options.owner) && GetWindowLongPtrW(options.owner, GWLP_USERDATA) == pending->ownerIdentity) {
        CComPtr<ItemWindow> source = ItemWindow::fromChildWindow(options.owner);
        if (source) source->close();
    }
    return 0;
}

bool ensureOpenCompletionWindow() {
    if (openCompletionWindow) return true;
    openReadyMessage = RegisterWindowMessageW(L"FileSpacer.FolderOpenReady");
    if (!openReadyMessage) return false;
    WNDCLASSW cls = {};
    cls.hInstance = GetModuleHandleW(nullptr);
    cls.lpszClassName = OPEN_COMPLETION_CLASS;
    cls.lpfnWndProc = folderOpenProc;
    if (!RegisterClassW(&cls)) return false;
    openCompletionSignal.reset(CreateEventW(nullptr, TRUE, FALSE, nullptr));
    if (!openCompletionSignal) {
        const DWORD error = GetLastError();
        UnregisterClassW(cls.lpszClassName, cls.hInstance);
        SetLastError(error);
        return false;
    }
    openCompletionWindow = CreateWindowExW(0, cls.lpszClassName, L"", 0, 0, 0, 0, 0,
        HWND_MESSAGE, nullptr, cls.hInstance, nullptr);
    if (!openCompletionWindow) {
        const DWORD error = GetLastError();
        openCompletionSignal.reset();
        UnregisterClassW(cls.lpszClassName, cls.hInstance);
        SetLastError(error);
    }
    return openCompletionWindow != nullptr;
}
} // namespace

static bool cancelOpens(HWND owner, bool all, bool navigationOnly);

FolderOpenResult requestFolderOpen(IShellItem *item, const wchar_t *path,
        const FolderOpenOptions &options, FolderOpenCompletion completion) {
    if (options.navigation) cancelOpens(options.owner, false, true);
    HRESULT result = S_OK;
    if (isProcessQuitRequested()) result = HRESULT_FROM_WIN32(ERROR_CANCELLED);
    else if (folderOpens.size() >= 256) result = HRESULT_FROM_WIN32(ERROR_BUSY);
    else if (!ensureOpenCompletionWindow()) result = HRESULT_FROM_WIN32(GetLastError());
    if (FAILED(result)) {
        if (completion) completion(FolderOpenResult::Failed, result, {});
        else if (options.owner && result == HRESULT_FROM_WIN32(ERROR_BUSY))
            MessageBoxW(options.owner, getErrorMessage(ERROR_BUSY).get(), getString(IDS_ERROR_CAPTION), MB_OK | MB_ICONERROR);
        return FolderOpenResult::Failed;
    }
    auto pending = std::unique_ptr<PendingOpen>(new PendingOpen);
    pending->options = options;
    pending->ownerIdentity = options.owner ? GetWindowLongPtrW(options.owner, GWLP_USERDATA) : 0;
    pending->completion = std::move(completion);
    auto work = std::make_shared<OpenWork>(options.cancelled);
    work->receiver = openCompletionWindow;
    work->signal = openCompletionSignal.get();
    work->token = ++nextOpenToken;
    work->relativeTo = options.relativeTo;
    work->relativePath = options.relativePath;
    work->original = options.item;
    if (options.restore)
        work->reopeningProperty.assign(options.reopening.key.begin(), options.reopening.key.end());
    work->parent = options.parent;
    pending->work = work;
    if (options.navigation && !SetPropW(options.owner, OPEN_REQUEST_PROPERTY, work.get())) {
        result = HRESULT_FROM_WIN32(GetLastError());
        if (pending->completion) pending->completion(FolderOpenResult::Failed, result, {});
        return FolderOpenResult::Failed;
    }
    if (path) work->path = path;
    if (item) {
        CComHeapPtr<ITEMIDLIST> id;
        result = SHGetIDListFromObject(item, &id);
        if (FAILED(result)) {
            if (pending->completion) pending->completion(FolderOpenResult::Failed, result, {});
            return FolderOpenResult::Failed;
        }
        work->original = std::shared_ptr<ITEMIDLIST>(id.Detach(), &CoTaskMemFree);
    }
    if (isProcessQuitRequested() || (options.owner && (!IsWindow(options.owner)
            || GetWindowLongPtrW(options.owner, GWLP_USERDATA) != pending->ownerIdentity))
            || (options.navigation && GetPropW(options.owner, OPEN_REQUEST_PROPERTY) != work.get())) {
        if (pending->completion) pending->completion(FolderOpenResult::Failed, HRESULT_FROM_WIN32(ERROR_CANCELLED), {});
        return FolderOpenResult::Failed;
    }
    pending->work = std::move(work);
    folderOpens.push_back(std::move(pending));
    startQueuedOpens();
    return FolderOpenResult::Pending;
}

static bool cancelOpens(HWND owner, bool all, bool navigationOnly) {
    // Callbacks can reenter this collection. Cancel a snapshot and release all
    // UI captures on this STA; running jobs retain only their independent data.
    std::vector<FolderOpenCompletion> callbacks;
    bool cancelled = false;
    for (auto &pending : folderOpens) {
        if ((!all && pending->options.owner != owner) || !pending->holdsProcess
                || (navigationOnly && !pending->options.navigation)) continue;
        pending->work->cancelled->store(true);
        cancelled = true;
        callbacks.push_back(std::move(pending->completion));
        if (pending->holdsProcess) { pending->holdsProcess = false; unlockProcess(); }
    }
    folderOpens.erase(std::remove_if(folderOpens.begin(), folderOpens.end(), [](const std::unique_ptr<PendingOpen> &pending) {
        return !pending->started && pending->work->cancelled->load();
    }), folderOpens.end());
    for (auto &callback : callbacks) if (callback) callback(FolderOpenResult::Failed, HRESULT_FROM_WIN32(ERROR_CANCELLED), {});
    return cancelled;
}
bool cancelFolderOpens(HWND owner) {
    // Ownerless requests (Explorer, Jump List) belong to no window: a destroyed
    // window's null handle must not select them.
    if (!owner) return false;
    RemovePropW(owner, OPEN_REQUEST_PROPERTY);
    return cancelOpens(owner, false, false);
}
void cancelAllFolderOpens() { cancelOpens(nullptr, true, false); }
HANDLE folderOpenCompletionEvent() { return openCompletionSignal.get(); }
bool takeFolderOpenCompletion(MSG &message) {
    if (!openCompletionWindow) return false;
    // Called only when the ordinary queue is empty, preserving close/input order.
    // Return through the normal dispatch path, including its Shell thread reference.
    ResetEvent(openCompletionSignal.get());
    for (const auto &pending : folderOpens) {
        if (!pending->work->ready.load(std::memory_order_acquire)) continue;
        message = {};
        message.hwnd = openCompletionWindow;
        message.message = openReadyMessage;
        message.wParam = pending->work->token;
        message.time = GetTickCount();
        GetCursorPos(&message.pt);
        SetEvent(openCompletionSignal.get()); // Recheck remaining completions after dispatch.
        return true;
    }
    return false;
}
void uninitFolderOpens() {
    cancelAllFolderOpens();
    for (auto &pending : folderOpens) {
        AcquireSRWLockExclusive(&pending->work->lock);
        pending->work->receiver = nullptr;
        pending->work->signal = nullptr;
        ReleaseSRWLockExclusive(&pending->work->lock);
    }
    folderOpens.clear();
    if (openCompletionWindow) {
        DestroyWindow(openCompletionWindow);
        openCompletionWindow = nullptr;
        UnregisterClassW(OPEN_COMPLETION_CLASS, GetModuleHandleW(nullptr));
    }
    openCompletionSignal.reset();
}

FolderOpenResult openFolderWindow(IShellItem *item, HMONITOR monitor, int showCmd,
        const ClosedWindow *reopening, HWND replacingWindow, const RECT *openingOrigin,
        const FolderOpenPreparation *prepared, CComPtr<ItemWindow> *createdWindow) {
    // The caller keeps its C++ window object alive, but Shell calls below may
    // destroy its HWND. Do not withdraw a subsequently recycled window handle.
    const LONG_PTR replacingIdentity = replacingWindow
        ? GetWindowLongPtrW(replacingWindow, GWLP_USERDATA) : 0;
    if (isProcessQuitRequested()) return FolderOpenResult::Failed;
    if (prepared ? prepared->controlPanel : isControlPanelFolder(item)) {
        if (isProcessQuitRequested()) return FolderOpenResult::Failed;
        CComPtr<IOpenControlPanel> panel;
        HRESULT result = panel.CoCreateInstance(CLSID_OpenControlPanel);
        if (checkHR(result)) result = panel->Open(nullptr, nullptr, nullptr);
        debugPrintf(L"Control Panel external open: HRESULT=0x%08lX\n",
            static_cast<unsigned long>(result));
        return checkHR(result) ? FolderOpenResult::OpenedExternally : FolderOpenResult::Failed;
    }
    std::wstring identity = prepared ? prepared->identity : getFolderIdentity(item);
    std::wstring property = folderWindowProperty(identity);
    if (property.empty())
        return FolderOpenResult::Failed;
    // A mutex is recursive on its owning thread. Reject a reentrant creation too.
    const auto &opens = pendingOpens();
    bool pending = std::find(opens.begin(), opens.end(), property) != opens.end();
    if (pending)
        return FolderOpenResult::Pending;
    FolderOpenLock lock(property);
    if (!lock)
        return FolderOpenResult::Failed;
    FolderWindowSearch search{property};
    BOOL enumerated = EnumWindows(findFolderWindow, reinterpret_cast<LPARAM>(&search));
    if (search.window) {
        if (createdWindow) {
            if (IsIconic(search.window)) ShowWindowAsync(search.window, SW_SHOWNOACTIVATE);
            SetWindowPos(search.window, HWND_TOP, 0, 0, 0, 0,
                SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE | SWP_ASYNCWINDOWPOS);
            return FolderOpenResult::Activated;
        }
        ShowWindowAsync(search.window, IsIconic(search.window) ? SW_RESTORE : SW_SHOW);
        SetForegroundWindow(search.window);
        ItemWindow::flashWindow(search.window);
        return FolderOpenResult::Activated;
    }
    if (!enumerated)
        return FolderOpenResult::Failed;
    if (isProcessQuitRequested()) return FolderOpenResult::Failed;
    CComPtr<FolderWindow> window;
    window.Attach(new FolderWindow(item, identity));
    if (reopening) window->setReopenState(*reopening);
    if (!replacingIdentity || GetWindowLongPtrW(replacingWindow, GWLP_USERDATA) != replacingIdentity)
        replacingWindow = nullptr;
    // A folder without a remembered position is placed around its source, even
    // when this opening closes the source: the source still counts here.
    if (!window->create(window->requestedRect(monitor, replacingWindow), showCmd, openingOrigin))
        return FolderOpenResult::Failed;
    // Withdraw once the window is placed. Failure restores only this source's
    // contribution; success leaves it withdrawn until its deferred destruction.
    PlacementWithdrawal withdrawal(settings::getSmartWindowPlacement() ? replacingWindow : nullptr);
    if (isProcessQuitRequested()) {
        HWND created = nullptr;
        if (SUCCEEDED(window->GetWindow(&created)) && created)
            PostMessageW(created, WM_CLOSE, 0, 0);
        return FolderOpenResult::Failed;
    }
    refreshReopenJumpLists();
    // Preserve foreground activation when a 32-bit Shell client launches this x64 server.
    if (showCmd == SW_SHOWNORMAL)
        window->setForeground();
    if (createdWindow) *createdWindow = static_cast<ItemWindow *>(window.p);
    withdrawal.commit();
    return FolderOpenResult::Created;
}

CComPtr<IShellItem> resolveLink(IShellItem *const linkItem) {
    // https://stackoverflow.com/a/46064112
    CComPtr<IShellLink> link;
    if (SUCCEEDED(linkItem->BindToHandler(nullptr, BHID_SFUIObject, IID_PPV_ARGS(&link)))) {
        // Resolving a shortcut to a drive can wait for the network. Its saved
        // PIDL is enough to dispatch the drive to the open worker.
        CComHeapPtr<ITEMIDLIST> stored;
        CComPtr<IShellItem> drive;
        if (SUCCEEDED(link->GetIDList(&stored)) && stored
                && SUCCEEDED(SHCreateItemFromIDList(stored, IID_PPV_ARGS(&drive)))
                && !driveRootPath(drive).empty()) return drive;
        if (checkHR(link->Resolve(nullptr, SLR_NO_UI | SLR_UPDATE))) {
            CComHeapPtr<ITEMIDLIST> targetPIDL;
            if (checkHR(link->GetIDList(&targetPIDL))) {
                CComPtr<IShellItem> targetItem;
                if (checkHR(SHCreateItemFromIDList(targetPIDL, IID_PPV_ARGS(&targetItem)))) {
                    SFGAOF attr;
                    if (FAILED(targetItem->GetAttributes(SFGAO_VALIDATE, &attr))) // doesn't exist
                        return linkItem;
                    // don't need to recurse, shortcuts to shortcuts are not allowed
                    return targetItem;
                }
            }
        }
    }
    return linkItem;
}

CComPtr<IShellItem> itemFromPath(wchar_t *path) {
    while (1) {
        CComPtr<IShellItem> item;
        // parse name vs display name https://stackoverflow.com/q/42966489
        HRESULT hr = SHCreateItemFromParsingName(path, nullptr, IID_PPV_ARGS(&item));
        if (checkHR(hr))
            return item;
        recordFolderPathFailure(path, hr);
        int result = MessageBox(nullptr, formatString(IDS_CANT_FIND_ITEM, path).get(),
            getString(IDS_ERROR_CAPTION), MB_CANCELTRYCONTINUE | MB_ICONERROR);
        if (result == IDCANCEL) {
            return nullptr;
        } else if (result == IDCONTINUE) {
            if (checkHR(SHGetKnownFolderItem(FOLDERID_Desktop, KF_FLAG_DEFAULT, nullptr,
                    IID_PPV_ARGS(&item))))
                return item;
        } // else retry
    }
}


void debugDisplayNames(HWND hwnd, IShellItem *const item) {
    static SIGDN nameTypes[] = {
        SIGDN_NORMALDISPLAY, SIGDN_PARENTRELATIVE,
        SIGDN_PARENTRELATIVEEDITING, SIGDN_PARENTRELATIVEFORUI,
        SIGDN_PARENTRELATIVEFORADDRESSBAR, SIGDN_FILESYSPATH,
        SIGDN_DESKTOPABSOLUTEEDITING, SIGDN_DESKTOPABSOLUTEPARSING,
        SIGDN_PARENTRELATIVEPARSING, SIGDN_URL
    };
    CComHeapPtr<wchar_t> names[_countof(nameTypes)];
    for (int i = 0; i < _countof(names); i++)
        checkHR(item->GetDisplayName(nameTypes[i], &names[i]));
    static const PROPERTYKEY *pkeys[] = {
        // https://learn.microsoft.com/en-us/windows/win32/properties/core-bumper
        &PKEY_ItemName, &PKEY_ItemNameDisplay,
        &PKEY_ItemNameDisplayWithoutExtension,
        &PKEY_ItemPathDisplay, &PKEY_ItemType,
        &PKEY_FileName, &PKEY_FileExtension,
        // https://learn.microsoft.com/en-us/windows/win32/properties/shell-bumper
        &PKEY_NamespaceCLSID,
    };
    CComHeapPtr<wchar_t> props[_countof(pkeys)];
    CComQIPtr<IShellItem2> item2(item);
    if (item2) {
        for (int i = 0; i < _countof(pkeys); i++)
            checkHR(item2->GetString(*pkeys[i], &props[i]));
    }
    showDebugMessage(hwnd, L"Item Display Names", L""
        "Normal Display:\t\t%1\r\n"             "Parent Relative:\t\t%2\r\n"
        "Parent Relative Editing:\t%3\r\n"      "Parent Relative UI (Win8):\t%4\r\n"
        "Parent Relative Address Bar:\t%5\r\n"  "File System Path:\t\t%6\r\n"
        "Desktop Absolute Editing:\t%7\r\n"     "Desktop Absolute Parsing:\t%8\r\n"
        "Parent Relative Parsing:\t%9\r\n"      "URL:\t\t\t%10\r\n"
        "System.ItemName:\t\t%11\r\n"           "System.ItemNameDisplay:\t%12\r\n"
        "System.ItemNameDisplayWithoutExtension: %13\r\n"
        "System.ItemPathDisplay:\t%14\r\n"      "System.ItemType:\t\t%15\r\n"
        "System.FileName:\t\t%16\r\n"           "System.FileExtension:\t%17\r\n"
        "System.NamespaceCLSID:\t%18",
        &*names[0], &*names[1], &*names[2], &*names[3], &*names[4], &*names[5],
        &*names[6], &*names[7], &*names[8], &*names[9],
        &*props[0], &*props[1], &*props[2], &*props[3], &*props[4], &*props[5],
        &*props[6], &*props[7]);
}

} // namespace
