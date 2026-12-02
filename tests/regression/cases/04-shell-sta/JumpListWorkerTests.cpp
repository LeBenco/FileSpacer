#include <common.h>
#include <windows.h>
#include <shlwapi.h>
#include <atlbase.h>
#include <atomic>
#include <cstdio>
#include <memory>
#include <stdexcept>

namespace {
using Handle = std::unique_ptr<void, decltype(&CloseHandle)>;
Handle entered{nullptr, &CloseHandle}, release{nullptr, &CloseHandle}, ack{nullptr, &CloseHandle};
std::atomic<int> attempts{0};
std::atomic_bool admit{false}, gateFailed{false}, failCreate{false};
std::atomic<HWND> workerWindow{nullptr};
std::atomic<IStream *> callbackTransport{nullptr};
std::atomic_bool callbackVisited{false};
const wchar_t workerClass[] = L"FileSpacer Jump List Worker Test";
void require(bool condition, const char *message) {
    if (!condition) throw std::runtime_error(message);
}
#include "JumpListStateProduction.inc"
#include "JumpListMutexProduction.inc"
// Standard IStream marshaling routes Stat back to this object's main STA.
class CallbackStream : public IStream {
    LONG references = 1;
    DWORD owner = GetCurrentThreadId();
public:
    STDMETHODIMP QueryInterface(REFIID iid, void **out) override {
        if (!out) return E_POINTER;
        *out = nullptr;
        if (iid != __uuidof(IUnknown) && iid != __uuidof(ISequentialStream) && iid != __uuidof(IStream))
            return E_NOINTERFACE;
        *out = static_cast<IStream *>(this); AddRef(); return S_OK;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return InterlockedIncrement(&references); }
    STDMETHODIMP_(ULONG) Release() override {
        const ULONG left = InterlockedDecrement(&references);
        if (!left) delete this;
        return left;
    }
    STDMETHODIMP Read(void *, ULONG, ULONG *) override { return E_NOTIMPL; }
    STDMETHODIMP Write(const void *, ULONG, ULONG *) override { return E_NOTIMPL; }
    STDMETHODIMP Seek(LARGE_INTEGER, DWORD, ULARGE_INTEGER *) override { return E_NOTIMPL; }
    STDMETHODIMP SetSize(ULARGE_INTEGER) override { return E_NOTIMPL; }
    STDMETHODIMP CopyTo(IStream *, ULARGE_INTEGER, ULARGE_INTEGER *, ULARGE_INTEGER *) override { return E_NOTIMPL; }
    STDMETHODIMP Commit(DWORD) override { return E_NOTIMPL; }
    STDMETHODIMP Revert() override { return E_NOTIMPL; }
    STDMETHODIMP LockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD) override { return E_NOTIMPL; }
    STDMETHODIMP UnlockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD) override { return E_NOTIMPL; }
    STDMETHODIMP Clone(IStream **) override { return E_NOTIMPL; }
    STDMETHODIMP Stat(STATSTG *state, DWORD) override {
        if (!state) return E_POINTER;
        if (GetCurrentThreadId() != owner) { gateFailed.store(true); return E_UNEXPECTED; }
        *state = {}; state->type = STGTY_STREAM; callbackVisited.store(true); return S_OK;
    }
};
LRESULT CALLBACK workerProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_APP) { SetEvent(ack.get()); return 0; }
    if (message == WM_APP + 1) {
        DestroyWindow(window); PostQuitMessage(0); return 0;
    }
    if (message == WM_NCDESTROY) {
        HWND expected = window; workerWindow.compare_exchange_strong(expected, nullptr);
    }
    return DefWindowProcW(window, message, wParam, lParam);
}
// Only the external update is substituted; worker ownership, wake coalescing,
// message pumping and stop/join are the actual production code.
bool updateReopenJumpLists(HANDLE cancel) {
    if (!workerWindow.load()) {
        workerWindow.store(CreateWindowExW(0, workerClass, L"", 0, 0, 0, 0, 0,
            HWND_MESSAGE, nullptr, GetModuleHandleW(nullptr), nullptr));
        if (!workerWindow.load()) { gateFailed.store(true); return false; }
    }
    ++attempts;
    SetEvent(entered.get());
    const HANDLE events[] = {cancel, release.get()};
    const DWORD waited = WaitForMultipleObjects(ARRAYSIZE(events), events, FALSE, 5000);
    if (waited == WAIT_OBJECT_0) {
        // The fixture owns this window; retire it on its STA, rather than
        // assuming thread exit will send a final message clearing our HWND.
        DestroyWindow(workerWindow.exchange(nullptr));
        if (IStream *transport = callbackTransport.exchange(nullptr)) {
            CComPtr<IStream> callback;
            HRESULT result = CoGetInterfaceAndReleaseStream(transport, __uuidof(IStream),
                reinterpret_cast<void **>(&callback));
            STATSTG state{};
            if (FAILED(result) || FAILED(callback->Stat(&state, STATFLAG_NONAME))) gateFailed.store(true);
        }
        return admit.load();
    }
    if (waited != WAIT_OBJECT_0 + 1) { gateFailed.store(true); return false; }
    return admit.load();
}
BOOL createWorker(LPTHREAD_START_ROUTINE routine, void *data, SHCT_FLAGS flags,
        LPTHREAD_START_ROUTINE callback, HANDLE *thread) {
    if (failCreate.exchange(false)) { SetLastError(ERROR_NOT_ENOUGH_MEMORY); return FALSE; }
    return SHCreateThreadWithHandle(routine, data, flags, callback, thread);
}
#define SHCreateThreadWithHandle createWorker
#include "JumpListWorkerProduction.inc"
#undef SHCreateThreadWithHandle
#include "JumpListStopProduction.inc"

void waitEntered() {
    require(WaitForSingleObject(entered.get(), 5000) == WAIT_OBJECT_0, "Worker did not enter the external operation");
}
void pumpWorker() {
    require(PostMessageW(workerWindow.load(), WM_APP, 0, 0) != FALSE, "Cannot post idle STA callback");
    require(WaitForSingleObject(ack.get(), 5000) == WAIT_OBJECT_0, "Persistent STA did not dispatch its callback");
    require(!gateFailed.load(), "Fixture watchdog expired");
}
struct MutexProbe {
    HANDLE mutex, cancel, entered;
    bool abandon = false, acquired = false;
};
DWORD WINAPI probeMutex(void *data) {
    auto probe = static_cast<MutexProbe *>(data);
    SetEvent(probe->entered);
    probe->acquired = probe->abandon ? WaitForSingleObject(probe->mutex, 0) == WAIT_OBJECT_0
        : acquireJumpListMutex(probe->mutex, probe->cancel);
    if (probe->acquired && !probe->abandon) ReleaseMutex(probe->mutex);
    return 0;
}
Handle startProbe(MutexProbe &probe) {
    HANDLE thread = nullptr;
    require(SHCreateThreadWithHandle(probeMutex, &probe, 0, nullptr, &thread) != FALSE, "Cannot start mutex probe");
    return Handle(thread, &CloseHandle);
}
void mutexCases() {
    Handle mutex(CreateMutexW(nullptr, FALSE, nullptr), &CloseHandle);
    Handle cancel(CreateEventW(nullptr, TRUE, FALSE, nullptr), &CloseHandle);
    Handle atWait(CreateEventW(nullptr, FALSE, FALSE, nullptr), &CloseHandle);
    require(mutex && cancel && atWait, "Mutex fixture creation failed");
    require(acquireJumpListMutex(mutex.get(), nullptr), "Ordinary acquisition failed");
    require(ReleaseMutex(mutex.get()) != FALSE, "Ordinary acquisition was not owned");
    require(acquireJumpListMutex(mutex.get(), cancel.get()), "Cancellable acquisition failed");
    require(ReleaseMutex(mutex.get()) != FALSE, "Cancellable acquisition was not owned");

    SetEvent(cancel.get());
    const bool acquiredAfterCancel = acquireJumpListMutex(mutex.get(), cancel.get());
    if (acquiredAfterCancel) ReleaseMutex(mutex.get());
    require(acquiredAfterCancel, "Shutdown discarded a final update despite a free mutex");
    // Another thread must acquire immediately: cancellation cannot retain ownership.
    MutexProbe available{mutex.get(), nullptr, atWait.get()};
    auto other = startProbe(available);
    const bool availablePromptly = WaitForSingleObject(other.get(), 1000) == WAIT_OBJECT_0;
    if (!availablePromptly) ReleaseMutex(mutex.get()); // Recover ownership if the code regresses.
    WaitForSingleObject(other.get(), INFINITE);
    require(availablePromptly && available.acquired, "Cancelled acquisition leaked mutex ownership");
    ResetEvent(cancel.get());
    while (WaitForSingleObject(atWait.get(), 0) == WAIT_OBJECT_0) {}

    require(WaitForSingleObject(mutex.get(), 0) == WAIT_OBJECT_0, "Cannot hold fixture mutex");
    MutexProbe blocked{mutex.get(), cancel.get(), atWait.get()};
    other = startProbe(blocked);
    const bool reached = WaitForSingleObject(atWait.get(), 5000) == WAIT_OBJECT_0;
    SetEvent(cancel.get());
    const bool cancelledPromptly = WaitForSingleObject(other.get(), 1000) == WAIT_OBJECT_0;
    ReleaseMutex(mutex.get()); // Always release and join before checking the observations.
    WaitForSingleObject(other.get(), INFINITE);
    require(reached && cancelledPromptly && !blocked.acquired, "Held mutex wait did not cancel");
    ResetEvent(cancel.get());

    MutexProbe abandoned{mutex.get(), nullptr, atWait.get()};
    abandoned.abandon = true;
    other = startProbe(abandoned);
    WaitForSingleObject(other.get(), INFINITE);
    require(abandoned.acquired, "Abandonment fixture never acquired the mutex");
    require(acquireJumpListMutex(mutex.get(), cancel.get()), "Shifted abandoned-mutex result was rejected");
    require(ReleaseMutex(mutex.get()) != FALSE, "Abandoned mutex ownership was not preserved");
}
void run() {
    mutexCases();
    entered.reset(CreateEventW(nullptr, FALSE, FALSE, nullptr));
    release.reset(CreateEventW(nullptr, TRUE, FALSE, nullptr));
    ack.reset(CreateEventW(nullptr, FALSE, FALSE, nullptr));
    require(entered && release && ack, "Worker fixture event creation failed");
    struct Cleanup {
        ~Cleanup() {
            SetEvent(release.get()); stopReopenJumpLists();
            if (IStream *pending = callbackTransport.exchange(nullptr)) {
                CoReleaseMarshalData(pending); pending->Release();
            }
        }
    } cleanup;

    failCreate.store(true);
    refreshReopenJumpLists();
    require(!refresh.thread && attempts.load() == 0, "Failed thread creation retained a worker");
    refreshReopenJumpLists(); waitEntered();
    refreshReopenJumpLists(); refreshReopenJumpLists();
    SetEvent(release.get()); pumpWorker();
    require(attempts.load() == 1, "A refused batch repeated its exhausted external wait");

    admit.store(true);
    refreshReopenJumpLists(); waitEntered(); pumpWorker();
    require(attempts.load() == 2, "A subsequent refresh was not admitted");
    ResetEvent(release.get());
    refreshReopenJumpLists(); waitEntered();
    refreshReopenJumpLists(); refreshReopenJumpLists();
    SetEvent(release.get()); waitEntered(); pumpWorker();
    require(attempts.load() == 4, "An admitted update lost or duplicated its coalesced successor");

    require(PostMessageW(workerWindow.load(), WM_APP + 1, 0, 0) != FALSE, "Cannot retire fixture window and idle worker");
    require(WaitForSingleObject(refresh.thread.get(), 5000) == WAIT_OBJECT_0, "Idle worker did not end");
    refreshReopenJumpLists(); waitEntered(); pumpWorker();
    require(attempts.load() == 5, "A later trigger did not restart a fully ended worker");

    CComPtr<IStream> callback;
    callback.Attach(new CallbackStream());
    IStream *transport = nullptr;
    require(SUCCEEDED(CoMarshalInterThreadInterfaceInStream(__uuidof(IStream), callback, &transport)),
        "Cannot marshal the main-STA callback");
    callbackTransport.store(transport);
    ResetEvent(release.get());
    refreshReopenJumpLists(); waitEntered();
    refreshReopenJumpLists(); // A newer closure arrived during admitted work.
    stopReopenJumpLists();
    require(attempts.load() == 7, "Shutdown discarded its final coalesced update");
    require(callbackVisited.load(), "Shutdown did not dispatch the main-STA COM callback");
    require(!gateFailed.load(), "Shutdown relied on the fixture timeout");
    require(WaitForSingleObject(refresh.thread.get(), 0) == WAIT_OBJECT_0 && !workerWindow.load(),
        "Shutdown returned before the owning STA ended");
    const int stoppedAt = attempts.load();
    refreshReopenJumpLists();
    require(attempts.load() == stoppedAt, "A new request restarted work after shutdown");
    std::puts("PASS: mutex cancellation/ownership, abandoned result, worker recovery/coalescing, idle STA callbacks and stop/join.");
}
}
int main() {
    if (FAILED(OleInitialize(nullptr))) return 1;
    WNDCLASSW cls{};
    cls.lpfnWndProc = workerProc; cls.hInstance = GetModuleHandleW(nullptr); cls.lpszClassName = workerClass;
    if (!RegisterClassW(&cls)) { OleUninitialize(); return 1; }
    int result = 0;
    try { run(); }
    catch (const std::exception &error) { std::fprintf(stderr, "FAIL: %s\n", error.what()); result = 1; }
    UnregisterClassW(workerClass, GetModuleHandleW(nullptr));
    OleUninitialize();
    return result;
}
