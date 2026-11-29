#include <common.h>
#include "ShellViewHost.h"
#include "MixedFolder.h"
#include <shlobj.h>
#include <shlwapi.h>
#include <propkey.h>
#include <propvarutil.h>
#include <cstdio>
#include <cstdlib>
#include <climits>
#include <cwchar>
#include <memory>
#include <stdexcept>
#include <vector>

namespace {
void need(bool value, const char *message) { if (!value) throw std::runtime_error(message); }
struct PropertyValue {
    PROPVARIANT value = {};
    ~PropertyValue() { PropVariantClear(&value); }
};
// The launcher extracts this unchanged method body from the reference revision.
// Both operands are real filesystem identifiers; source is its native folder.
struct ReferenceCompare {
    CComPtr<IShellFolder2> source;
    bool server = false;
    HRESULT compare(LPARAM flags, PCUIDLIST_RELATIVE left, PCUIDLIST_RELATIVE right)
#include "ReferenceCompareBody.inc"
};

struct State { filespacer::ShellViewHost host; bool enumerated = false; };
LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_NCCREATE)
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW *>(lParam)->lpCreateParams));
    auto *state = reinterpret_cast<State *>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (state && message == WM_APP + 2 && state->host.isViewNotification(wParam)) {
        state->enumerated = true; return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}
struct Events : IExplorerBrowserEvents {
    LONG references = 1;
    State *state;
    HWND window;
    bool navigated = false;
    HRESULT observed = E_PENDING;
    Events(State *owner, HWND frame) : state(owner), window(frame) {}
    STDMETHODIMP QueryInterface(REFIID iid, void **out) override {
        if (!out) return E_POINTER; *out = nullptr;
        if (iid != IID_IUnknown && iid != IID_IExplorerBrowserEvents) return E_NOINTERFACE;
        *out = static_cast<IExplorerBrowserEvents *>(this); AddRef(); return S_OK;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return static_cast<ULONG>(InterlockedIncrement(&references)); }
    STDMETHODIMP_(ULONG) Release() override { const auto count = InterlockedDecrement(&references); if (!count) delete this; return static_cast<ULONG>(count); }
    STDMETHODIMP OnNavigationPending(PCIDLIST_ABSOLUTE) override { return S_OK; }
    STDMETHODIMP OnNavigationComplete(PCIDLIST_ABSOLUTE) override { navigated = true; return S_OK; }
    STDMETHODIMP OnNavigationFailed(PCIDLIST_ABSOLUTE) override { observed = E_FAIL; return S_OK; }
    STDMETHODIMP OnViewCreated(IShellView *view) override {
        ULONG_PTR generation = 0;
        observed = state->host.observeView(view, window, WM_APP + 1, WM_APP + 2, generation);
        return S_OK;
    }
};
struct Host {
    State state;
    HWND window = nullptr;
    CComPtr<Events> events;
    ~Host() { state.host.destroy(); if (window) DestroyWindow(window); }
    void open(IShellItem *item) {
        window = CreateWindowW(L"FileSpacer sort procedure", L"Sort procedure CPU", WS_OVERLAPPEDWINDOW | WS_VISIBLE,
            40, 40, 850, 600, nullptr, nullptr, GetModuleHandleW(nullptr), &state);
        need(window != nullptr, "Frame creation failed");
        RECT bounds = {}; GetClientRect(window, &bounds);
        FOLDERSETTINGS settings = {FVM_DETAILS, 0}; events.Attach(new Events(&state, window));
        need(SUCCEEDED(state.host.initialize(window, bounds, settings, nullptr, events)), "Host initialization failed");
        need(SUCCEEDED(state.host.navigate(item, true, true)), "Mixed navigation failed");
        const ULONGLONG deadline = GetTickCount64() + 45000;
        while ((!state.enumerated || !events->navigated) && GetTickCount64() < deadline) {
            MSG message;
            while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&message); DispatchMessageW(&message); }
            MsgWaitForMultipleObjects(0, nullptr, FALSE, 5, QS_ALLINPUT);
        }
        need(state.enumerated && events->navigated && SUCCEEDED(events->observed), "Native enumeration did not complete");
    }
};
struct Cpu { ULONGLONG thread, process, cycles; };
ULONGLONG ticks(const FILETIME &time) { return (static_cast<ULONGLONG>(time.dwHighDateTime) << 32) | time.dwLowDateTime; }
Cpu sample() {
    FILETIME created = {}, exited = {}, kernel = {}, user = {};
    Cpu result = {};
    need(GetThreadTimes(GetCurrentThread(), &created, &exited, &kernel, &user) != FALSE, "Thread CPU unavailable");
    result.thread = ticks(kernel) + ticks(user);
    need(GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user) != FALSE, "Process CPU unavailable");
    result.process = ticks(kernel) + ticks(user);
    need(QueryThreadCycleTime(GetCurrentThread(), &result.cycles) != FALSE, "Thread cycles unavailable");
    return result;
}
int expected(int left, int right, int column) {
    if (column == 1) { left = (left * 73) % 2048; right = (right * 73) % 2048; }
    if (column == 2) { left = left % 2 ? 0 : 1 + ((left * 31) % 2048); right = right % 2 ? 0 : 1 + ((right * 31) % 2048); }
    return left < right ? -1 : left > right ? 1 : 0;
}
void measure(const wchar_t *fixture, FILE *csv, bool capacity) {
    const int count = capacity ? 9000 : 2048;
    CComPtr<IShellItem> native;
    need(SUCCEEDED(SHCreateItemFromParsingName(fixture, nullptr, IID_PPV_ARGS(&native))), "Fixture unavailable");
    ReferenceCompare reference;
    need(SUCCEEDED(native->BindToHandler(nullptr, BHID_SFObject, IID_PPV_ARGS(&reference.source))), "Native reference folder unavailable");
    Host owner; owner.open(native);
    CComPtr<IFolderView> view;
    need(SUCCEEDED(owner.state.host.currentView(IID_PPV_ARGS(&view))), "Native view unavailable");
    CComPtr<IShellFolder2> folder;
    need(SUCCEEDED(view->GetFolder(IID_PPV_ARGS(&folder))), "Provider folder unavailable");
    CComQIPtr<filespacer::IMixedFolder> marker(folder);
    need(marker != nullptr, "The measured folder is not the real mixed provider");
    CComPtr<IEnumIDList> enumeration;
    need(SUCCEEDED(view->Items(SVGIO_ALLVIEW, IID_PPV_ARGS(&enumeration))), "View items unavailable");
    using Child = std::unique_ptr<ITEMID_CHILD, decltype(&CoTaskMemFree)>;
    std::vector<Child> ids;
    std::vector<int> indexes;
    for (;;) {
        CComHeapPtr<ITEMID_CHILD> id;
        const HRESULT next = enumeration->Next(1, &id, nullptr);
        if (next == S_FALSE) break;
        need(next == S_OK && id, "Item enumeration failed");
        STRRET text = {}; CComHeapPtr<wchar_t> name;
        need(SUCCEEDED(folder->GetDisplayNameOf(id, SHGDN_INFOLDER | SHGDN_FORPARSING, &text))
            && SUCCEEDED(StrRetToStrW(&text, id, &name)) && wcsncmp(name, L"item-", 5) == 0, "Unexpected fixture identity");
        const int index = static_cast<int>(wcstol(name + 5, nullptr, 10));
        need(index >= 0 && index < count, "Fixture index out of range");
        indexes.push_back(index); ids.emplace_back(id.Detach(), &CoTaskMemFree);
    }
    need(ids.size() == static_cast<size_t>(count), "Wrong fixture size");
    const SHCOLUMNID keys[] = {PKEY_ItemNameDisplay, PKEY_DateModified, PKEY_Size};
    const char *names[] = {"Name", "Date", "Size"};
    std::fputs("column,arm,repetition,calls,thread_cpu_ms,process_cpu_ms,thread_cycles\n", csv);
    for (int column = 0; column < 3; ++column) {
        UINT rule = UINT_MAX;
        for (UINT candidate = 0; candidate < 32; ++candidate) {
            SHCOLUMNID key = {};
            if (SUCCEEDED(folder->MapColumnToSCID(candidate, &key)) && key.fmtid == keys[column].fmtid && key.pid == keys[column].pid) { rule = candidate; break; }
        }
        need(rule != UINT_MAX, "Measured column unavailable");
        std::vector<int> orders;
        for (size_t i = 0; i < ids.size(); ++i) orders.push_back(expected(indexes[i], indexes[(i * 17 + 7) % ids.size()], column));
        for (int repetition = -1; repetition < (capacity ? 1 : 7); ++repetition) {
            for (int arm = 0; arm < 2; ++arm) {
                const bool baseline = ((repetition + arm + 2) % 2) == 0;
                const int rounds = repetition < 0 || capacity ? 1 : 512;
                unsigned failures = 0;
                const Cpu before = sample();
                for (int round = 0; round < rounds; ++round) {
                    for (size_t i = 0; i < ids.size(); ++i) {
                        const size_t other = (i * 17 + 7) % ids.size();
                        const HRESULT hr = baseline ? reference.compare(rule, ids[i].get(), ids[other].get())
                            : folder->CompareIDs(rule, ids[i].get(), ids[other].get());
                        const short order = static_cast<short>(HRESULT_CODE(hr));
                        const int sign = order < 0 ? -1 : order > 0 ? 1 : 0;
                        failures += FAILED(hr) || sign != orders[i];
                    }
                }
                const Cpu after = sample();
                need(failures == 0, "A compared result failed or changed order");
                if (repetition >= 0) std::fprintf(csv, "%s,%s,%d,%zu,%.4f,%.4f,%llu\n", names[column],
                    baseline ? "reference" : "candidate", repetition, ids.size() * static_cast<size_t>(rounds),
                    static_cast<double>(after.thread - before.thread) / 10000.0,
                    static_cast<double>(after.process - before.process) / 10000.0, after.cycles - before.cycles);
            }
        }
    }
}
}
int wmain(int argc, wchar_t **argv) {
    if ((argc != 3 && (argc != 4 || wcscmp(argv[3], L"capacity") != 0)) || FAILED(OleInitialize(nullptr))) return 2;
    int result = 0;
    try {
        WNDCLASSW type = {}; type.hInstance = GetModuleHandleW(nullptr); type.lpfnWndProc = windowProc; type.lpszClassName = L"FileSpacer sort procedure";
        need(RegisterClassW(&type) != 0, "Window class unavailable");
        FILE *raw = nullptr; need(_wfopen_s(&raw, argv[2], L"wb") == 0 && raw, "CPU output unavailable");
        std::unique_ptr<FILE, decltype(&std::fclose)> csv(raw, &std::fclose);
        measure(argv[1], csv.get(), argc == 4); need(std::fflush(csv.get()) == 0, "CPU output write failed");
        std::puts("PASS: paired real-provider CompareIDs CPU; every comparison checked against fixture values.");
    } catch (const std::exception &error) { std::fprintf(stderr, "%s\n", error.what()); result = 1; }
    OleUninitialize(); return result;
}
