#include <common.h>
#include <windows.h>
#include <shlwapi.h>
#include <atomic>
#include <cstdio>
#include <memory>
#include <stdexcept>

namespace {
using Handle = std::unique_ptr<void, decltype(&CloseHandle)>;
Handle entered{nullptr, &CloseHandle}, release{nullptr, &CloseHandle}, idle{nullptr, &CloseHandle};
std::atomic<int> attempts{0}, processReferences{0};
std::atomic_bool admit{false};
std::atomic_bool gateFailed{false};
void require(bool condition, const char *message) {
    if (!condition) throw std::runtime_error(message);
}
void lockProcess() { ++processReferences; }
void unlockProcess() {
    if (--processReferences == 0) SetEvent(idle.get());
}
// Only the external operation is substituted. Admission, coalescing, actual
// Shell worker creation, locking and process-reference cleanup are production code.
bool updateReopenJumpLists() {
    ++attempts;
    SetEvent(entered.get());
    if (WaitForSingleObject(release.get(), 5000) != WAIT_OBJECT_0) {
        gateFailed.store(true); return false;
    }
    return admit.load();
}
SRWLOCK refreshLock = SRWLOCK_INIT;
bool refreshRunning = false, refreshPending = false;
#include "JumpListWorkerProduction.inc"

void waitEntered() {
    require(WaitForSingleObject(entered.get(), 5000) == WAIT_OBJECT_0, "Worker did not enter the external operation");
}
void waitIdle() {
    require(WaitForSingleObject(idle.get(), 5000) == WAIT_OBJECT_0, "Worker leaked its process lifetime reference");
    require(processReferences.load() == 0 && !refreshRunning, "Worker did not reset its admission state");
    require(!gateFailed.load(), "Fixture watchdog expired");
}
void run() {
    entered.reset(CreateEventW(nullptr, FALSE, FALSE, nullptr));
    release.reset(CreateEventW(nullptr, TRUE, FALSE, nullptr));
    idle.reset(CreateEventW(nullptr, FALSE, FALSE, nullptr));
    require(entered && release && idle, "Fixture event creation failed");
    struct Cleanup {
        ~Cleanup() {
            SetEvent(release.get());
            if (processReferences.load()) WaitForSingleObject(idle.get(), 5000);
        }
    } cleanup;

    refreshReopenJumpLists(); waitEntered();
    refreshReopenJumpLists(); refreshReopenJumpLists();
    SetEvent(release.get()); waitIdle();
    require(attempts.load() == 1, "A refused batch repeated its exhausted external wait");

    // Refusal must not latch the worker busy or discard a later independent trigger.
    admit.store(true);
    refreshReopenJumpLists(); waitEntered(); waitIdle();
    require(attempts.load() == 2, "A subsequent refresh was not admitted");

    ResetEvent(release.get());
    refreshReopenJumpLists(); waitEntered();
    refreshReopenJumpLists(); refreshReopenJumpLists();
    SetEvent(release.get()); waitIdle();
    require(attempts.load() == 4, "An admitted update lost or duplicated its coalesced successor");
    std::puts("PASS: refused batch exits, later refresh is admitted, successful refresh retains one coalesced successor.");
}
}
int main() {
    try { run(); return 0; }
    catch (const std::exception &error) { std::fprintf(stderr, "FAIL: %s\n", error.what()); return 1; }
}
