// SPDX-License-Identifier: GPL-3.0-only; Copyright (C) 2026 Benco
// Based on ChromaFiler, Copyright (C) 2023 J. van't Hoog.
#include <common.h>
#include "ShellItemMenu.h"
#include "COMUtils.h"
#include "ShellMenuIcons.h"
#include "ClosedWindows.h"
#include "main.h"
#include "resource.h"
#include <atlbase.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <propkey.h>
#include <propvarutil.h>
#include <utility>
#include <type_traits>

namespace filespacer {
namespace {
UINT nextToken = 0; // UI only.
constexpr LPARAM showMenu = 1, cancelMenu = 2;
struct CloseEvent { void operator()(void *value) const { if (value) CloseHandle(value); } };
using Event = std::unique_ptr<void, CloseEvent>;
struct MenuCloser { void operator()(std::remove_pointer_t<HMENU> *value) const { if (value) ::DestroyMenu(value); } };
using Menu = std::unique_ptr<std::remove_pointer_t<HMENU>, MenuCloser>;
struct DeleteBitmap { void operator()(std::remove_pointer_t<HBITMAP> *value) const { if (value) DeleteObject(value); } };
using Bitmap = std::unique_ptr<std::remove_pointer_t<HBITMAP>, DeleteBitmap>;

// This lifetime covers native cleanup too, but is acquired only for an actual
// command. Pending/abandoned menu preparation must not hold the last window open.
struct InvocationLifetime {
    bool acquired = false;
    void acquire() { if (!acquired) { lockProcess(); acquired = true; } }
    ~InvocationLifetime() { if (acquired) unlockProcess(); }
};
struct OleApartment {
    HRESULT result = OleInitialize(nullptr);
    ~OleApartment() { if (SUCCEEDED(result)) OleUninitialize(); }
};

// A per-invocation Shell reference with an event, so the owning STA can pump
// until asynchronous clients finish, without a polling timer or a UI-thread join.
class InvocationReference : public UnknownImpl {
    SRWLOCK lock = SRWLOCK_INIT;
    ULONG references = 1;
public:
    Event idle{CreateEventW(nullptr, TRUE, TRUE, nullptr)};
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void **out) override {
        if (!out) return E_POINTER;
        *out = nullptr;
        if (iid != IID_IUnknown) return E_NOINTERFACE;
        *out = static_cast<IUnknown *>(this);
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override {
        AcquireSRWLockExclusive(&lock);
        const ULONG count = ++references;
        ResetEvent(idle.get());
        ReleaseSRWLockExclusive(&lock);
        return count;
    }
    ULONG STDMETHODCALLTYPE Release() override {
        AcquireSRWLockExclusive(&lock);
        const ULONG count = --references;
        if (count == 1) SetEvent(idle.get());
        ReleaseSRWLockExclusive(&lock);
        if (!count) delete this;
        return count;
    }
};

struct MenuThread;
struct MenuLane {
    std::atomic_bool busy{false}, started{false};
    std::atomic<HWND> window{nullptr};
    // At most one admitted request, transferred from the UI to this STA.
    std::atomic<std::shared_ptr<ShellItemMenu> *> pending{nullptr};
    MenuThread *current = nullptr; // Owning STA only.
};
// Trivially destructible process-lifetime endpoints. Native Shell continuations
// can arrive after InvokeCommand returns, without retaining its thread reference.
MenuLane menuLanes[2];
static_assert(std::is_trivially_destructible<MenuLane>::value, "Menu endpoints must survive CRT teardown");

struct MenuThread {
    std::shared_ptr<ShellItemMenu> request;
    InvocationLifetime &lifetime;
    MenuLane &lane;
    HWND window = nullptr;
    Menu root;
    Bitmap placeholder;
    ShellMenuIcons icons;
    CComPtr<IContextMenu> handler;
    CComPtr<IContextMenu2> active2;
    CComPtr<IContextMenu3> active3;
    CComPtr<IContextMenu> selectedHandler;
    UINT selectedCommand = 0;
    POINT selectedPoint = {};
    bool done = false;

    ~MenuThread() {
        lane.current = nullptr; // Messages dispatched during cleanup no longer reach this session.
        icons.stop();
        root.reset();
        placeholder.reset();
        active3.Release(); active2.Release(); selectedHandler.Release(); handler.Release();
        if (window) {
            RemovePropW(window, ShellItemMenu::sourceProperty());
            RemovePropW(window, ShellItemMenu::tokenProperty());
        }
    }
    bool usable() const { return request->current() && !request->cancelled.load(); }
    bool foreground() const { return request->ownsWindow(GetForegroundWindow()); }
    HRESULT nativeMenu(const ShellItemMenu::Entry &entry, CComPtr<IContextMenu> &result, Menu &menu, UINT flags) {
        CComPtr<IShellItem> item;
        HRESULT error = SHCreateItemFromIDList(entry.item.get(), IID_PPV_ARGS(&item));
        if (FAILED(error) || !usable()) return FAILED(error) ? error : HRESULT_FROM_WIN32(ERROR_CANCELLED);
        error = item->BindToHandler(nullptr, BHID_SFUIObject, IID_PPV_ARGS(&result));
        if (FAILED(error) || !usable()) return FAILED(error) ? error : HRESULT_FROM_WIN32(ERROR_CANCELLED);
        menu.reset(CreatePopupMenu());
        if (!menu) return HRESULT_FROM_WIN32(GetLastError());
        error = result->QueryContextMenu(menu.get(), 0, IDM_SHELL_FIRST, IDM_SHELL_LAST, flags);
        if (!usable()) return HRESULT_FROM_WIN32(ERROR_CANCELLED);
        return error;
    }
    HRESULT prepare() {
        if (!request->quickAccess) {
            if (request->entries.size() != 1 || !request->entries[0].item) return E_INVALIDARG;
            const HRESULT result = nativeMenu(request->entries[0], handler, root, request->flags);
            if (SUCCEEDED(result)) { active2 = handler; active3 = handler; }
            return result;
        }
        root.reset(CreatePopupMenu());
        if (!root) return HRESULT_FROM_WIN32(GetLastError());
        MENUINFO layout = {sizeof(layout)};
        layout.fMask = MIM_STYLE; layout.dwStyle = MNS_CHECKORBMP;
        if (!SetMenuInfo(root.get(), &layout)) return HRESULT_FROM_WIN32(GetLastError());
        if (!request->entries.empty()) {
            BITMAPINFO info = {{sizeof(BITMAPINFOHEADER), request->iconSize, -request->iconSize, 1, 32, BI_RGB}};
            void *pixels = nullptr;
            placeholder.reset(CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &pixels, nullptr, 0));
            if (!placeholder) {
                const DWORD failure = GetLastError(); // Not set by every failure.
                return failure ? HRESULT_FROM_WIN32(failure) : E_OUTOFMEMORY;
            }
            ZeroMemory(pixels, static_cast<size_t>(request->iconSize) * request->iconSize * sizeof(DWORD));
        }
        for (size_t index = 0; index < request->entries.size(); ++index) {
            std::wstring label;
            for (wchar_t character : request->entries[index].name) {
                label += character;
                if (character == L'&') label += character;
            }
            const UINT command = static_cast<UINT>(index + 1);
            MENUITEMINFO image = {sizeof(image)};
            image.fMask = MIIM_BITMAP; image.hbmpItem = placeholder.get();
            if (!AppendMenuW(root.get(), MF_STRING, command, label.c_str())
                    || !SetMenuItemInfoW(root.get(), command, FALSE, &image)) return HRESULT_FROM_WIN32(GetLastError());
        }
        if (request->entries.empty() && !AppendMenuW(root.get(), MF_STRING | MF_GRAYED, 0, request->emptyLabel.c_str()))
            return HRESULT_FROM_WIN32(GetLastError());
        return S_OK;
    }
    void invoke(IContextMenu *menu, UINT command, POINT point) {
        if (!usable() || !foreground()) return;
        request->phase.store(ShellItemMenu::Invoking, std::memory_order_release);
        lifetime.acquire();
        CComPtr<InvocationReference> reference;
        reference.Attach(new InvocationReference);
        if (!reference->idle) { request->error = HRESULT_FROM_WIN32(GetLastError()); return; }
        CComPtr<IUnknown> previous;
        HRESULT result = SHGetThreadRef(&previous);
        if (FAILED(result) && result != E_NOINTERFACE) { request->error = result; return; }
        result = SHSetThreadRef(reference);
        if (FAILED(result)) { request->error = result; return; }
        CMINVOKECOMMANDINFOEX info = {sizeof(info)};
        info.fMask = CMIC_MASK_UNICODE | CMIC_MASK_PTINVOKE | CMIC_MASK_ASYNCOK | CMIC_MASK_FLAG_LOG_USAGE;
        if (GetKeyState(VK_CONTROL) < 0) info.fMask |= CMIC_MASK_CONTROL_DOWN;
        if (GetKeyState(VK_SHIFT) < 0) info.fMask |= CMIC_MASK_SHIFT_DOWN;
        info.hwnd = window;
        info.lpVerb = MAKEINTRESOURCEA(command - IDM_SHELL_FIRST);
        info.lpVerbW = MAKEINTRESOURCEW(command - IDM_SHELL_FIRST);
        info.nShow = SW_SHOWNORMAL; info.ptInvoke = point;
        try { request->error = menu->InvokeCommand(reinterpret_cast<CMINVOKECOMMANDINFO *>(&info)); }
        catch (const std::bad_alloc &) { request->error = E_OUTOFMEMORY; }
        catch (...) { request->error = E_UNEXPECTED; }
        if (FAILED(SHSetThreadRef(previous))) std::abort(); // Never leave a dangling TLS reference.
        HANDLE idle = reference->idle.get();
        while (WaitForSingleObject(idle, 0) != WAIT_OBJECT_0) {
            const DWORD wait = MsgWaitForMultipleObjectsEx(1, &idle, INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
            if (wait == WAIT_FAILED) std::abort();
            MSG message = {};
            while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
                TranslateMessage(&message); DispatchMessageW(&message);
            }
        }
        request->outcome = ShellItemMenu::NativeCommand;
        if (request->quickAccess) refreshReopenJumpLists(); // This existing trigger is SRW-locked and starts its own STA.
    }
    void context(size_t index) {
        if (!usable() || index >= request->entries.size()) return;
        POINT point = {};
        if (!GetCursorPos(&point)) return;
        CComPtr<IContextMenu> context;
        Menu menu;
        UINT flags = CMF_NORMAL | CMF_ITEMMENU;
        if (GetKeyState(VK_SHIFT) < 0) flags |= CMF_EXTENDEDVERBS;
        const HRESULT result = nativeMenu(request->entries[index], context, menu, flags);
        if (FAILED(result) || !usable() || !foreground()) {
            if (!foreground()) request->cancelled = true;
            if (request->cancelled) EndMenu();
            return;
        }
        CComPtr<IContextMenu2> previous2 = active2;
        CComPtr<IContextMenu3> previous3 = active3;
        active2 = context; active3 = context;
        const UINT command = TrackPopupMenuEx(menu.get(), TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_RECURSE,
            point.x, point.y, window, nullptr);
        active2 = previous2; active3 = previous3;
        if (!usable()) { EndMenu(); return; }
        if (usable() && command >= IDM_SHELL_FIRST && command <= IDM_SHELL_LAST) {
            selectedHandler = context; selectedCommand = command; selectedPoint = point;
            EndMenu();
        }
    }
    void show() {
        if (!usable() || GetForegroundWindow() != request->source) { request->cancelled = true; done = true; return; }
        const HKL keyboard = request->keyboard.load();
        if (keyboard) ActivateKeyboardLayout(keyboard, 0);
        request->phase.store(ShellItemMenu::Showing, std::memory_order_release);
        if (!SetForegroundWindow(window)) { request->cancelled = true; done = true; return; }
        if (request->quickAccess) {
            std::vector<std::wstring> paths;
            for (const auto &entry : request->entries) paths.push_back(entry.path);
            icons.start(window, root.get(), request->iconSize, std::move(paths));
        }
        const UINT command = TrackPopupMenuEx(root.get(), TPM_RETURNCMD | (request->quickAccess ? 0 : TPM_RIGHTBUTTON),
            request->point.x, request->point.y, window, nullptr);
        PostMessageW(window, WM_NULL, 0, 0);
        request->controlDown = GetKeyState(VK_CONTROL) < 0;
        icons.stop();
        active3.Release(); active2.Release();
        if (usable() && foreground()) {
            if (selectedHandler) invoke(selectedHandler, selectedCommand, selectedPoint);
            else if (request->quickAccess && command && command <= request->entries.size()) {
                request->destination = command - 1; request->outcome = ShellItemMenu::OpenDestination;
            } else if (!request->quickAccess && command >= IDM_SHELL_FIRST && command <= IDM_SHELL_LAST) {
                wchar_t verb[64] = {};
                // Many handlers have no canonical verb: failure is ordinary here.
                const bool hasVerb = SUCCEEDED(handler->GetCommandString(command - IDM_SHELL_FIRST, GCS_VERBW, nullptr,
                    reinterpret_cast<char *>(verb), _countof(verb)));
                if (usable() && foreground()) {
                    if (hasVerb && lstrcmpiW(verb, L"rename") == 0) request->outcome = ShellItemMenu::Rename;
                    else invoke(handler, command, request->point);
                }
            }
        }
        done = true;
    }
    static LRESULT dispatch(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
        if (message == WM_NCCREATE) {
            const auto create = reinterpret_cast<CREATESTRUCTW *>(lParam);
            SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
        }
        auto lane = reinterpret_cast<MenuLane *>(GetWindowLongPtrW(window, GWLP_USERDATA));
        auto self = lane ? lane->current : nullptr;
        if (message == WM_NCDESTROY) { SetWindowLongPtrW(window, GWLP_USERDATA, 0); return DefWindowProcW(window, message, wParam, lParam); }
        if (!self) return message == WM_CLOSE ? 0 : DefWindowProcW(window, message, wParam, lParam);
        if (message == ShellItemMenu::message() && wParam == self->request->token) {
            if (lParam == showMenu && self->request->phase == ShellItemMenu::Ready) self->show();
            else if (lParam == cancelMenu) { EndMenu(); if (self->request->phase < ShellItemMenu::Showing) self->done = true; }
            return 0;
        }
        if (message == WM_CLOSE || message == WM_CANCELMODE) {
            self->request->cancelled = true; EndMenu();
            if (self->request->phase < ShellItemMenu::Showing) self->done = true;
            return 0;
        }
        if (message == WM_ACTIVATE && LOWORD(wParam) == WA_INACTIVE
                && self->request->phase == ShellItemMenu::Showing && !self->request->ownsWindow(reinterpret_cast<HWND>(lParam))) {
            self->request->cancelled = true; EndMenu();
        }
        if (message == WM_MENURBUTTONUP && self->request->quickAccess
                && reinterpret_cast<HMENU>(lParam) == self->root.get()) { self->context(wParam); return 0; }
        if (message == WM_INITMENUPOPUP || message == WM_DRAWITEM || message == WM_MEASUREITEM || message == WM_MENUCHAR) {
            LRESULT result = 0;
            if (self->active3 && SUCCEEDED(self->active3->HandleMenuMsg2(message, wParam, lParam, &result))) return result;
            if (!self->active3 && self->active2 && SUCCEEDED(self->active2->HandleMenuMsg(message, wParam, lParam))) return 0;
        }
        return DefWindowProcW(window, message, wParam, lParam);
    }
    static LRESULT CALLBACK procedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
        try { return dispatch(window, message, wParam, lParam); }
        catch (const std::bad_alloc &) {
            auto lane = reinterpret_cast<MenuLane *>(GetWindowLongPtrW(window, GWLP_USERDATA));
            auto self = lane ? lane->current : nullptr;
            if (self) { self->request->error = E_OUTOFMEMORY; self->done = true; EndMenu(); }
            return 0;
        }
    }
};
} // namespace

const wchar_t *ShellItemMenu::windowClass() { return L"FileSpacer Item Menu Owner"; }
const wchar_t *ShellItemMenu::sourceProperty() { return L"FileSpacer.ItemMenuSource"; }
const wchar_t *ShellItemMenu::tokenProperty() { return L"FileSpacer.ItemMenuToken"; }
UINT ShellItemMenu::message() { static const UINT value = RegisterWindowMessageW(L"FileSpacer.ItemMenuState"); return value; }
ShellItemMenu::ShellItemMenu(HWND owner, bool quick, POINT position)
    : source(owner), token(++nextToken ? nextToken : ++nextToken), quickAccess(quick), point(position) {
    originalFocus = GetFocus();
    GetWindowRect(source, &sourceBounds);
    keyboard = GetKeyboardLayout(0);
    ULONG count = 0, size = 0;
    if (GetThreadPreferredUILanguages(MUI_LANGUAGE_NAME, &count, nullptr, &size) && size) {
        languages.resize(size);
        if (!GetThreadPreferredUILanguages(MUI_LANGUAGE_NAME, &count, &languages[0], &size)) languages.clear();
    }
}
bool ShellItemMenu::current() const {
    return !cancelled.load() && reinterpret_cast<UINT_PTR>(GetPropW(source, tokenProperty())) == token;
}
bool ShellItemMenu::start() {
    static ATOM type = 0; // start is UI only.
    if (!type) {
        WNDCLASSW definition = {};
        definition.hInstance = GetModuleHandleW(nullptr); definition.lpfnWndProc = MenuThread::procedure;
        definition.lpszClassName = windowClass();
        type = RegisterClassW(&definition);
    }
    if (!type || !message() || !SetPropW(source, tokenProperty(), reinterpret_cast<HANDLE>(static_cast<UINT_PTR>(token)))) {
        error = HRESULT_FROM_WIN32(GetLastError()); return false;
    }
    for (auto &lane : menuLanes) {
        bool available = false;
        if (!lane.busy.compare_exchange_strong(available, true)) continue;
        std::unique_ptr<std::shared_ptr<ShellItemMenu>> argument(new (std::nothrow) std::shared_ptr<ShellItemMenu>(shared_from_this()));
        if (!argument) { error = E_OUTOFMEMORY; lane.busy = false; return false; }
        // A lane that stopped between an admission and its final check can leave
        // that request behind: complete it as abandoned rather than leak it.
        const std::unique_ptr<std::shared_ptr<ShellItemMenu>> residual(
            lane.pending.exchange(argument.release(), std::memory_order_acq_rel));
        if (residual) {
            const auto &orphan = *residual;
            orphan->error = E_ABORT;
            orphan->phase.store(Complete, std::memory_order_release);
            PostMessageW(orphan->source, message(), orphan->token, 0);
        }
        bool stopped = false;
        DWORD failure = ERROR_SUCCESS;
        if (lane.started.compare_exchange_strong(stopped, true)) {
            if (SHCreateThread(run, &lane, CTF_KEYBOARD_LOCALE, nullptr)) return true;
            failure = GetLastError();
            lane.started = false;
        } else {
            // A stopping lane has withdrawn its window: posting to null would
            // reach this thread and report a delivery that never happens.
            const HWND window = lane.window.load();
            if (window && PostMessageW(window, WM_NULL, 0, 0)) return true;
            failure = window ? GetLastError() : ERROR_INVALID_WINDOW_HANDLE;
        }
        const std::unique_ptr<std::shared_ptr<ShellItemMenu>> reclaimed(lane.pending.exchange(nullptr));
        // The lane took the request meanwhile: it reports the completion itself.
        if (!reclaimed) return true;
        error = failure ? HRESULT_FROM_WIN32(failure) : E_FAIL;
        lane.busy = false;
        cancel(); return false;
    }
    error = HRESULT_FROM_WIN32(ERROR_BUSY); return false;
}
void ShellItemMenu::cancel() {
    cancelled = true;
    if (reinterpret_cast<UINT_PTR>(GetPropW(source, tokenProperty())) == token) RemovePropW(source, tokenProperty());
    AcquireSRWLockShared(&lock);
    if (worker) PostMessageW(worker, message(), token, cancelMenu);
    ReleaseSRWLockShared(&lock);
}
void ShellItemMenu::show() {
    keyboard = GetKeyboardLayout(0);
    AcquireSRWLockShared(&lock);
    if (worker && !PostMessageW(worker, message(), token, showMenu)) cancelled = true;
    ReleaseSRWLockShared(&lock);
}
void ShellItemMenu::restoreKeyboardLayout() const {
    const HKL original = keyboard.load();
    if (phase < Showing || GetForegroundWindow() != source || GetKeyboardLayout(0) != original) return;
    AcquireSRWLockShared(&lock);
    DWORD process = 0;
    const DWORD thread = worker && reinterpret_cast<UINT_PTR>(GetPropW(worker, tokenProperty())) == token
        ? GetWindowThreadProcessId(worker, &process) : 0;
    const HKL current = thread && process == GetCurrentProcessId() ? GetKeyboardLayout(thread) : nullptr;
    ReleaseSRWLockShared(&lock);
    if (current && current != original) ActivateKeyboardLayout(current, 0);
}
bool ShellItemMenu::ownsWindow(HWND window) const {
    AcquireSRWLockShared(&lock);
    const HWND owner = worker;
    ReleaseSRWLockShared(&lock);
    if (!owner || reinterpret_cast<UINT_PTR>(GetPropW(owner, tokenProperty())) != token) return false;
    DWORD process = 0;
    if (GetWindowThreadProcessId(window, &process) == 0 || process != GetCurrentProcessId()) return false;
    for (unsigned depth = 0; window && depth < 32; ++depth, window = GetWindow(window, GW_OWNER))
        if (window == owner) return true;
    return false;
}
DWORD WINAPI ShellItemMenu::run(void *parameter) {
    auto &lane = *static_cast<MenuLane *>(parameter);
    struct ReleaseLane {
        MenuLane &lane;
        ~ReleaseLane() { lane.started = false; lane.busy = false; }
    } release{lane}; // Runs after apartment cleanup, including failed startup.
    OleApartment apartment;
    HWND window = nullptr;
    if (SUCCEEDED(apartment.result)) {
        window = CreateWindowExW(WS_EX_TOOLWINDOW, windowClass(), L"", WS_POPUP, 0, 0, 0, 0,
            nullptr, nullptr, GetModuleHandleW(nullptr), &lane);
    }
    const HRESULT error = FAILED(apartment.result) ? apartment.result : window ? S_OK : HRESULT_FROM_WIN32(GetLastError());
    lane.window = window;
    for (;;) {
        const std::unique_ptr<std::shared_ptr<ShellItemMenu>> argument(lane.pending.exchange(nullptr, std::memory_order_acquire));
        if (argument) {
            if (SUCCEEDED(error)) runRequest(*argument, &lane);
            else {
                const auto &request = *argument;
                request->error = error;
                request->phase.store(Complete, std::memory_order_release);
                PostMessageW(request->source, message(), request->token, 0);
            }
            if (SUCCEEDED(error)) lane.busy = false;
        }
        if (FAILED(error)) break;
        MSG message = {};
        if (GetMessageW(&message, nullptr, 0, 0) <= 0) break;
        // A native continuation may itself block. It occupies this lane too;
        // a new caller may reserve at most one request, never an unbounded queue.
        bool available = false;
        const bool reserved = lane.busy.compare_exchange_strong(available, true);
        TranslateMessage(&message); DispatchMessageW(&message);
        if (reserved) lane.busy = false;
    }
    lane.busy = true;
    const std::unique_ptr<std::shared_ptr<ShellItemMenu>> abandoned(lane.pending.exchange(nullptr));
    if (abandoned) {
        const auto &request = *abandoned;
        request->error = E_ABORT;
        request->phase.store(Complete, std::memory_order_release);
        PostMessageW(request->source, message(), request->token, 0);
    }
    lane.window = nullptr;
    if (window) DestroyWindow(window);
    return 0;
}
void ShellItemMenu::runRequest(const std::shared_ptr<ShellItemMenu> &request, void *parameter) {
    auto &lane = *static_cast<MenuLane *>(parameter);
    InvocationLifetime invocation;
    bool reported = false;
    try {
        if (request->current()) {
            if (!request->languages.empty()) SetThreadPreferredUILanguages(MUI_LANGUAGE_NAME, request->languages.c_str(), nullptr);
            MenuThread thread{request, invocation, lane};
            thread.window = lane.window;
            lane.current = &thread;
            if (!thread.window) request->error = HRESULT_FROM_WIN32(GetLastError());
            else {
                const RECT &bounds = request->sourceBounds;
                if (bounds.right > bounds.left && bounds.bottom > bounds.top
                        && !SetWindowPos(thread.window, nullptr, bounds.left, bounds.top,
                            bounds.right - bounds.left, bounds.bottom - bounds.top, SWP_NOZORDER | SWP_NOACTIVATE))
                    request->error = HRESULT_FROM_WIN32(GetLastError());
                if (!SetPropW(thread.window, sourceProperty(), request->source)
                        || !SetPropW(thread.window, tokenProperty(), reinterpret_cast<HANDLE>(static_cast<UINT_PTR>(request->token)))) {
                    request->error = HRESULT_FROM_WIN32(GetLastError());
                }
                if (SUCCEEDED(request->error) && !request->applicationID.empty()) {
                    CComPtr<IPropertyStore> properties;
                    PROPVARIANT value = {};
                    HRESULT result = SHGetPropertyStoreForWindow(thread.window, IID_PPV_ARGS(&properties));
                    if (SUCCEEDED(result)) result = InitPropVariantFromString(request->applicationID.c_str(), &value);
                    if (SUCCEEDED(result)) result = properties->SetValue(PKEY_AppUserModel_ID, value);
                    PropVariantClear(&value);
                    if (SUCCEEDED(result)) result = properties->Commit();
                    if (FAILED(result)) request->error = result;
                }
                AcquireSRWLockExclusive(&request->lock); request->worker = thread.window; ReleaseSRWLockExclusive(&request->lock);
                if (SUCCEEDED(request->error) && request->current()) request->error = thread.prepare();
                if (SUCCEEDED(request->error) && request->current()) {
                    request->phase.store(Ready, std::memory_order_release);
                    if (!PostMessageW(request->source, message(), request->token, 0)) request->cancelled = true;
                    MSG message = {};
                    while (!thread.done && !request->cancelled && GetMessageW(&message, nullptr, 0, 0) > 0) {
                        TranslateMessage(&message); DispatchMessageW(&message);
                    }
                }
                request->phase.store(Complete, std::memory_order_release);
                if (request->current() && thread.foreground()) SetForegroundWindow(request->source);
                reported = PostMessageW(request->source, message(), request->token, 0) != FALSE;
                if (!reported) request->cancelled = true;
                // Keep the host identity valid through the UI's activation and
                // completion notifications. The UI acknowledges by cancellation;
                // neither side joins the other or shares native interfaces.
                MSG message = {};
                while (request->current() && GetMessageW(&message, nullptr, 0, 0) > 0) {
                    TranslateMessage(&message); DispatchMessageW(&message);
                }
                AcquireSRWLockExclusive(&request->lock); request->worker = nullptr; ReleaseSRWLockExclusive(&request->lock);
            }
        }
    } catch (const std::bad_alloc &) { request->error = E_OUTOFMEMORY; }
    AcquireSRWLockExclusive(&request->lock); request->worker = nullptr; ReleaseSRWLockExclusive(&request->lock);
    request->phase.store(Complete, std::memory_order_release);
    if (!reported) PostMessageW(request->source, message(), request->token, 0);
}

} // namespace filespacer
