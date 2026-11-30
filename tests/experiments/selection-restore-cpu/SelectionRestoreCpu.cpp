// Optional CPU experiment in the existing real Shell host.
#define wmain placementReferenceEntry
#include "PlacementTests.cpp"
#undef wmain

namespace filespacer {
HRESULT referenceCaptureViewScroll(IShellView *, const std::function<bool()> &, std::vector<uint8_t> &);
HRESULT referenceRestoreViewScroll(IShellView *, const std::vector<uint8_t> &, const std::function<bool()> &);
}
#define captureSpatialSelection referenceCaptureSpatialSelection
#define nativeViewSelection referenceNativeViewSelection
#define captureReopenSelection referenceCaptureReopenSelection
#define restoreReopenSelection referenceRestoreReopenSelection
#define captureViewScroll referenceCaptureViewScroll
#define restoreViewScroll referenceRestoreViewScroll
#include "SelectionReference.inc"
#undef restoreViewScroll
#undef captureViewScroll
#undef restoreReopenSelection
#undef captureReopenSelection
#undef nativeViewSelection
#undef captureSpatialSelection

namespace {
struct CpuSample { ULONGLONG thread = 0, process = 0, cycles = 0; };
ULONGLONG ticks(const FILETIME &value) {
    return (static_cast<ULONGLONG>(value.dwHighDateTime) << 32) | value.dwLowDateTime;
}
CpuSample sample() {
    FILETIME created = {}, exited = {}, kernel = {}, user = {};
    CpuSample value;
    need(GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user) != FALSE, "Process CPU unavailable");
    value.process = ticks(kernel) + ticks(user);
    need(GetThreadTimes(GetCurrentThread(), &created, &exited, &kernel, &user) != FALSE, "Thread CPU unavailable");
    value.thread = ticks(kernel) + ticks(user);
    need(QueryThreadCycleTime(GetCurrentThread(), &value.cycles) != FALSE, "Thread cycles unavailable");
    return value;
}
void accumulate(CpuSample &total, const CpuSample &before, const CpuSample &after) {
    total.thread += after.thread - before.thread;
    total.process += after.process - before.process;
    total.cycles += after.cycles - before.cycles;
}
using OwnedId = std::unique_ptr<ITEMID_CHILD, decltype(&CoTaskMemFree)>;
enum class Scenario : unsigned char { Changes, UnchangedAll, UnchangedPartial };
HRESULT restore(bool reference, IShellView *view, std::vector<uint8_t> &pending,
        const std::function<bool()> &current) {
    return reference ? filespacer::referenceRestoreReopenSelection(view, pending, current, nullptr)
        : filespacer::restoreReopenSelection(view, pending, current);
}
void exactSelection(IFolderView2 *view, const std::vector<OwnedId> &ids, size_t selected) {
    int count = 0;
    need(view->ItemCount(SVGIO_SELECTION, &count) == S_OK && count == static_cast<int>(selected), "Wrong selection count");
    for (size_t i = 0; i < ids.size(); ++i) {
        DWORD state = 0;
        need(view->GetSelectionState(ids[i].get(), &state) == S_OK
            && ((state & SVSI_SELECT) != 0) == (i < selected), "Wrong selected identity");
    }
}
std::vector<uint8_t> duplicateSnapshot(PCUITEMID_CHILD first, PCUITEMID_CHILD second) {
    struct Header { uint32_t version = 1, selected = 3, flags = 0; POINT offset = {}; } header;
    CComPtr<IStream> stream;
    stream.Attach(SHCreateMemStream(nullptr, 0));
    need(stream && IStream_Write(stream, &header, sizeof(header)) == S_OK, "No duplicate snapshot stream");
    need(IStream_WritePidl(stream, first) == S_OK && IStream_WritePidl(stream, first) == S_OK
        && IStream_WritePidl(stream, second) == S_OK, "Duplicate snapshot write failed");
    ULARGE_INTEGER size = {};
    LARGE_INTEGER zero = {};
    need(IStream_Size(stream, &size) == S_OK && size.QuadPart <= INT32_MAX
        && stream->Seek(zero, STREAM_SEEK_SET, nullptr) == S_OK, "Duplicate snapshot size unavailable");
    std::vector<uint8_t> bytes(static_cast<size_t>(size.QuadPart));
    need(IStream_Read(stream, bytes.data(), static_cast<ULONG>(bytes.size())) == S_OK, "Duplicate snapshot read failed");
    return bytes;
}
void compare(PlacementHost &owner, FILE *csv, UINT mode, Scenario kind) {
    auto view = owner.view();
    need(SUCCEEDED(view->SetCurrentViewMode(mode)), "View mode unavailable");
    view = owner.view();
    UINT observedMode = 0;
    need(view->GetCurrentViewMode(&observedMode) == S_OK && observedMode == mode, "Unexpected actual view mode");
    const unsigned generation = owner.events->generation;
    const auto current = [&]() { return IsWindow(owner.frame) && owner.events->generation == generation; };
    std::vector<OwnedId> ids;
    for (int i = 0; i < 5000; ++i) {
        CComHeapPtr<ITEMID_CHILD> id;
        need(view->Item(i, &id) == S_OK && id, "View identifier unavailable");
        ids.emplace_back(id.Detach(), &CoTaskMemFree);
    }
    const bool unchanged = kind != Scenario::Changes;
    const size_t selected = kind == Scenario::UnchangedAll ? ids.size() : 2048;
    need(owner.events->shell->SelectItem(nullptr, SVSI_DESELECTOTHERS) == S_OK, "Initial clear failed");
    for (size_t i = 0; i < selected; ++i)
        need(owner.events->shell->SelectItem(ids[i].get(), SVSI_SELECT | SVSI_NOTAKEFOCUS) == S_OK, "Initial select failed");
    need(owner.events->shell->SelectItem(ids[selected - 1].get(), SVSI_SELECT | SVSI_FOCUSED | SVSI_NOTAKEFOCUS) == S_OK, "Initial focus failed");
    std::vector<uint8_t> snapshot;
    need(filespacer::captureReopenSelection(owner.events->shell, current, snapshot) == S_OK && !snapshot.empty(), "Snapshot capture failed");
    exactSelection(view, ids, selected);
    auto reset = [&](int scenario) {
        if (unchanged) return;
        if (scenario != 2)
            need(owner.events->shell->SelectItem(ids[0].get(), SVSI_NOTAKEFOCUS) == S_OK, "Subset reset failed");
        if (scenario != 0)
            need(owner.events->shell->SelectItem(ids[3000].get(), SVSI_SELECT | SVSI_NOTAKEFOCUS) == S_OK, "Overlap reset failed");
    };
    // Warm both bodies on all scenarios before collecting counters.
    for (int scenario = 0; scenario < (unchanged ? 1 : 3); ++scenario) for (int arm = 0; arm < 2; ++arm) {
        reset(scenario);
        auto pending = snapshot;
        need(restore(arm == 0, owner.events->shell, pending, current) == S_OK && pending.empty(), "Warm-up restore failed");
        exactSelection(view, ids, selected);
    }
    const char *names[] = {"add-one", "replace-one", "remove-one"};
    for (int scenario = 0; scenario < (unchanged ? 1 : 3); ++scenario) for (int repetition = 0; repetition < 7; ++repetition) {
        for (int arm = 0; arm < 2; ++arm) {
            const bool reference = ((arm + repetition) % 2) == 0;
            CpuSample procedure;
            constexpr int calls = 32;
            const auto blockBefore = sample();
            for (int call = 0; call < calls; ++call) {
                reset(scenario);
                auto pending = snapshot;
                const auto before = sample();
                const HRESULT result = restore(reference, owner.events->shell, pending, current);
                const auto after = sample();
                accumulate(procedure, before, after);
                need(result == S_OK && pending.empty() && current(), "Measured restore failed");
            }
            const auto blockAfter = sample();
            CpuSample block;
            accumulate(block, blockBefore, blockAfter);
            exactSelection(view, ids, selected);
            DWORD state = 0;
            need(view->GetSelectionState(ids[selected - 1].get(), &state) == S_OK && (state & SVSI_FOCUSED), "Focus identity changed");
            const char *name = kind == Scenario::UnchangedAll ? "unchanged-all"
                : kind == Scenario::UnchangedPartial ? "unchanged-partial" : names[scenario];
            std::fprintf(csv, "%u,%s,%s,%d,%d,%.4f,%.4f,%llu,%.4f,%.4f,%llu\n", mode, name,
                reference ? "reference" : "candidate", repetition, calls,
                static_cast<double>(procedure.thread) / 10000.0, static_cast<double>(procedure.process) / 10000.0, procedure.cycles,
                static_cast<double>(block.thread) / 10000.0, static_cast<double>(block.process) / 10000.0, block.cycles);
            need(std::fflush(csv) == 0, "CPU output failed");
        }
    }
    if (unchanged) {
        auto cancelled = snapshot;
        unsigned checks = 0;
        need(filespacer::restoreReopenSelection(owner.events->shell, cancelled, [&]() { return ++checks < 20; }) == E_ABORT
            && cancelled.empty(), "Mid-operation cancellation did not consume snapshot");
        exactSelection(view, ids, selected);
    }
    // A duplicate must not bypass the fallback and retain an unrelated identity.
    for (int arm = 0; arm < 2; ++arm) {
        need(owner.events->shell->SelectItem(nullptr, SVSI_DESELECTOTHERS) == S_OK, "Duplicate clear failed");
        need(owner.events->shell->SelectItem(ids[0].get(), SVSI_SELECT | SVSI_NOTAKEFOCUS) == S_OK
            && owner.events->shell->SelectItem(ids[3000].get(), SVSI_SELECT | SVSI_NOTAKEFOCUS) == S_OK, "Duplicate initial state failed");
        auto pending = duplicateSnapshot(ids[0].get(), ids[1].get());
        need(restore(arm == 0, owner.events->shell, pending, current) == S_OK && pending.empty(), "Duplicate fallback failed");
        exactSelection(view, ids, 2);
    }
    auto cancelled = snapshot;
    need(filespacer::restoreReopenSelection(owner.events->shell, cancelled, []() { return false; }) == E_ABORT
        && cancelled.empty(), "Cancellation did not consume snapshot");
    exactSelection(view, ids, 2);
}
}
int wmain(int argc, wchar_t **argv) {
    if (argc != 3 && argc != 4) return 2;
    Scenario kind = Scenario::Changes;
    if (argc == 4) {
        if (wcscmp(argv[3], L"unchanged-all") == 0) kind = Scenario::UnchangedAll;
        else if (wcscmp(argv[3], L"unchanged-partial") == 0) kind = Scenario::UnchangedPartial;
        else return 2;
    }
    if (FAILED(OleInitialize(nullptr))) return 2;
    filespacer::initDPI();
    WNDCLASSW type = {};
    type.hInstance = GetModuleHandleW(nullptr);
    type.lpfnWndProc = DefWindowProcW;
    type.lpszClassName = L"FileSpacer Placement Prototype";
    int result = 0;
    try {
        need(RegisterClassW(&type) != 0, "Host class unavailable");
        FILE *raw = nullptr;
        need(_wfopen_s(&raw, argv[2], L"wb") == 0 && raw, "CPU output unavailable");
        std::unique_ptr<FILE, decltype(&std::fclose)> csv(raw, &std::fclose);
        std::fputs("mode,scenario,arm,repetition,calls,procedure_thread_ms,procedure_process_ms,procedure_cycles,block_thread_ms,block_process_ms,block_cycles\n", csv.get());
        PlacementHost owner;
        owner.create(argv[1]);
        compare(owner, csv.get(), FVM_ICON, kind);
        compare(owner, csv.get(), FVM_DETAILS, kind);
        std::puts("PASS: exact partial selection, focus, duplicate fallback and cancellation; CPU counters collected on the native procedure and reset/restore block.");
    } catch (const std::exception &failure) {
        std::fprintf(stderr, "FAIL: %s\n", failure.what());
        result = 1;
    }
    UnregisterClassW(type.lpszClassName, type.hInstance);
    OleUninitialize();
    return result;
}
