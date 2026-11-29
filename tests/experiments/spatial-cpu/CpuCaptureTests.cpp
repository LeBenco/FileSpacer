// CPU-only comparison in the existing real Shell host; never a regression gate.
#define wmain placementReferenceEntry
#include "PlacementTests.cpp"
#undef wmain

// The launcher supplies the unmodified source from the requested Git revision.
#define extendIconBaseline referenceExtendIconBaseline
#define mergeIconChanges referenceMergeIconChanges
#define captureIconPositions referenceCaptureIconPositions
#define prepareIconPositions referencePrepareIconPositions
#define applyIconPositions referenceApplyIconPositions
#define applySavedIconPositions referenceApplySavedIconPositions
#define restoreIconGridPositions referenceRestoreIconGridPositions
#define restoreIconPositions referenceRestoreIconPositions
#include "CaptureReference.inc"
#undef restoreIconPositions
#undef restoreIconGridPositions
#undef applySavedIconPositions
#undef applyIconPositions
#undef prepareIconPositions
#undef captureIconPositions
#undef mergeIconChanges
#undef extendIconBaseline

namespace {
struct CpuSample {
    ULONGLONG thread = 0, process = 0, cycles = 0;
};
ULONGLONG ticks(const FILETIME &value) {
    return (static_cast<ULONGLONG>(value.dwHighDateTime) << 32) | value.dwLowDateTime;
}
CpuSample cpuSample() {
    FILETIME created = {}, exited = {}, kernel = {}, user = {};
    CpuSample sample;
    need(GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user) != FALSE, "Process CPU query failed");
    sample.process = ticks(kernel) + ticks(user);
    need(GetThreadTimes(GetCurrentThread(), &created, &exited, &kernel, &user) != FALSE, "Thread CPU query failed");
    sample.thread = ticks(kernel) + ticks(user);
    need(QueryThreadCycleTime(GetCurrentThread(), &sample.cycles) != FALSE, "Thread cycle query failed");
    return sample;
}

void compareRestoreCpu(IFolderView *view, const std::function<bool()> &current,
        const std::vector<uint8_t> &saved, FILE *csv) {
    CComPtr<IShellFolder> folder;
    need(view->GetFolder(IID_PPV_ARGS(&folder)) == S_OK && current(), "Native parent unavailable");
    std::vector<uint8_t> observed = saved, wanted;
    filespacer::PreparedIconPositions prepared;
    auto run = [&](bool reference, bool complete) {
        HRESULT result = S_OK;
        if (complete) result = filespacer::captureIconPositions(view, current, true, {}, observed);
        if (result == S_OK) result = reference
            ? filespacer::referenceMergeIconChanges(saved, {}, observed, true, wanted, folder, current)
            : filespacer::mergeIconChanges(saved, {}, observed, true, wanted, folder, current);
        if (result == S_OK && complete)
            result = filespacer::prepareIconPositions(view, wanted, current, prepared);
        return result;
    };
    need(run(true, true) == S_OK && run(false, true) == S_OK && wanted == saved
        && prepared.items.empty(), "Restore warm-up changed the layout");
    std::fputs("phase,arm,repetition,calls,thread_cpu_ms,process_cpu_ms,thread_cycles,bytes\n", csv);
    for (int repetition = 0; repetition < 7; ++repetition) {
        for (int phase = 0; phase < 2; ++phase) {
            for (int arm = 0; arm < 2; ++arm) {
                const bool reference = ((repetition + arm) % 2) == 0;
                const bool complete = phase != 0;
                constexpr int calls = 16;
                HRESULT result = S_OK;
                const auto before = cpuSample();
                for (int call = 0; call < calls; ++call) {
                    result = run(reference, complete);
                    if (result != S_OK) break;
                }
                const auto after = cpuSample();
                need(result == S_OK && current() && observed == saved && wanted == saved
                    && (!complete || prepared.items.empty()), "Compared restoration changed or failed");
                std::fprintf(csv, "%s,%s,%d,%d,%.4f,%.4f,%llu,%zu\n", complete ? "complete" : "merge",
                    reference ? "baseline" : "candidate", repetition, calls,
                    static_cast<double>(after.thread - before.thread) / 10000.0,
                    static_cast<double>(after.process - before.process) / 10000.0,
                    after.cycles - before.cycles, wanted.size());
            }
        }
    }
}
}

int wmain(int argc, wchar_t **argv) {
    if ((argc != 3 && (argc != 4 || wcscmp(argv[3], L"restore") != 0)) || FAILED(OleInitialize(nullptr))) return 2;
    const bool restore = argc == 4;
    filespacer::initDPI();
    WNDCLASSW type = {};
    type.hInstance = GetModuleHandleW(nullptr);
    type.lpfnWndProc = DefWindowProcW;
    type.lpszClassName = L"FileSpacer Placement Prototype";
    int result = 0;
    try {
        need(RegisterClassW(&type) != 0, "Host class registration failed");
        FILE *raw = nullptr;
        need(_wfopen_s(&raw, argv[2], L"wb") == 0 && raw, "CPU result file unavailable");
        std::unique_ptr<FILE, decltype(&std::fclose)> csv(raw, &std::fclose);
        if (!restore) std::fputs("arm,repetition,calls,thread_cpu_ms,process_cpu_ms,thread_cycles,bytes\n", csv.get());
        PlacementHost owner;
        owner.create(argv[1]);
        auto view = owner.view();
        const unsigned generation = owner.events->generation;
        auto current = [&]() { return owner.events->generation == generation && IsWindow(owner.frame); };
        std::vector<uint8_t> expected, observed;
        need(filespacer::referenceCaptureIconPositions(view, current, true, {}, expected, false) == S_OK, "Reference warm-up failed");
        need(filespacer::captureIconPositions(view, current, true, {}, observed) == S_OK && observed == expected,
            "Candidate must capture exactly the same identities and positions");
        // Readiness and warm-up are outside the measured interval. There is no
        // message pumping, sleeping, verification or output inside the batch.
        if (restore) compareRestoreCpu(view, current, expected, csv.get());
        else for (int repetition = 0; repetition < 7; ++repetition) {
            for (int arm = 0; arm < 2; ++arm) {
                const bool reference = ((repetition + arm) % 2) == 0;
                constexpr int calls = 64;
                HRESULT captured = S_OK;
                const CpuSample before = cpuSample();
                for (int call = 0; call < calls; ++call) {
                    captured = reference ? filespacer::referenceCaptureIconPositions(view, current, true, {}, observed, false)
                        : filespacer::captureIconPositions(view, current, true, {}, observed);
                    if (captured != S_OK) break;
                }
                const CpuSample after = cpuSample();
                need(captured == S_OK && observed == expected && current(), "Measured capture changed or failed");
                std::fprintf(csv.get(), "%s,%d,%d,%.4f,%.4f,%llu,%zu\n", reference ? "baseline" : "candidate",
                    repetition, calls, static_cast<double>(after.thread - before.thread) / 10000.0,
                    static_cast<double>(after.process - before.process) / 10000.0,
                    after.cycles - before.cycles, observed.size());
            }
        }
        need(filespacer::captureIconPositions(view, current, false, expected, observed) == S_OK && observed == expected,
            "Incomplete capture must keep the same saved identities");
        need(filespacer::captureIconPositions(view, []() { return false; }, true, {}, observed) == E_ABORT && observed.empty(),
            "Cancelled capture exposed partial data");
        need(std::fflush(csv.get()) == 0, "CPU result write failed");
        std::puts(restore ? "PASS: CPU-only merge and complete restore preparation comparison; exact bytes and move plans verified."
            : "PASS: CPU-only capture comparison; exact bytes, partial capture and cancellation verified.");
    } catch (const std::exception &error) {
        std::fprintf(stderr, "FAIL: %s\n", error.what());
        result = 1;
    }
    UnregisterClassW(type.lpszClassName, type.hInstance);
    OleUninitialize();
    return result;
}
