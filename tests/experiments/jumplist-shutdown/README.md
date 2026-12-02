# Jump List worker shutdown qualification, 2 December 2026

Baseline: `cdd7e81e`, including the preceding validated automatic-update
cancellation. Branch: `codex/jumplist-shutdown`. This is the remaining Jump List
part of R10 in the [responsiveness audit](../responsiveness-audit/README.md).

## Finding and correction

Jump List refreshes already run outside the UI. Their process reference keeps
FileSpacer alive after its windows close. Each cross-process mutex attempt has
a ten-second timeout, but requests coalesced during that wait caused the same
worker to repeat it immediately. Startup also has an independent update worker.
Consequently, a ten-second per-attempt limit did not bound process shutdown to
ten seconds. The controlled baseline observed three waits across two threads,
including two successive timeouts on one thread.

`ClosedWindows.cpp/.h` now report whether the update acquired the mutex. A batch
which could not acquire it discards requests accumulated during that failed
attempt and releases its process reference. A later trigger can start another
batch. An admitted update still runs its coalesced successor, since inputs can
change while the native work is running. The existing timeout, native Shell
operations, spatial history and positive/abandoned acquisition behavior remain.

This changes process shutdown under contention. It makes no rendering-speed or
CPU-saving claim, and the controlled windows were already usable before the fix.

## Executed validation

Host MSVC/NMAKE Debug x64 builds, dedicated VMs, ordinary guest user, isolated
preferences/storage. All completed final runs returned zero, restored test state,
left production unchanged and reported no cleanup error. Seven final case
executions passed; the complete regression suite was not rerun for this contained
worker change.

| Qualification | Run | Result |
| --- | --- | --- |
| Baseline, Windows 11 | `1a39785a758849b781f0e1261b38ed51` | PASS control: held mutex, timeout and held icon-boundary scenarios; two-window closure to exit **17,973.921 ms** under continued contention; 3 attempts across 2 workers. |
| Corrected application, Windows 11 | `1abc059908fd4562bf27302e738541b8` | PASS: **7,971.334 ms**, 2 attempts across 2 workers, no repeat by either worker. |
| Corrected application, Windows 10 | `495412ec88b44bcb9f4a7311e45740be` | PASS: **8,093.505 ms**, same admission and recovery assertions. |
| STA lifetime and durable worker case, Windows 11 | `7ff3929007244101a9774865a8022cdb` | 2/2 PASS. |
| Same cases, Windows 10 | `62e2b246432843c1a30c61ed54fd7437` | 2/2 PASS. |
| Spatial persistence after closure, Windows 11 | `a8ee5500c2824e98b66405cc60984700` | 1/1 PASS. |

Elapsed observations use the same two-window scenario and include closure
dispatch. Some of the initial mutex wait has elapsed before closing begins;
the approximately eight-second observation is not a new timeout or deadline.

The real application probe acquires the actual named mutex before launching
FileSpacer. A temporary wrapper in `ClosedWindows.obj` records entry, return
status and executing thread identity; it does not change the mutex wait. Two
native views share the same PID and UI thread and accept navigation, selection
and Ctrl+L while that worker is held. After closing both, the process must remain
alive while work is held, then exit normally on release or its actual timeout.
The normal executable is restored and its hash checked after each probe.

A separate gate immediately before `SHGetFileInfoW` qualifies the existing worker
lifetime and release recovery. It is not a blocked third-party icon-handler or
SMB experiment. Release observations include a deliberate 500 ms negative
observation: their elapsed totals are not independent performance benchmarks.

The first control, `a7daf90007294f58a7996ce94f40ecc7`, failed its fixture assertion
because it assumed only two total calls and overlooked the startup worker. The
corrected control counts timeouts per actual thread; the original failure is not
reported as a successful complete run.

The durable `04-shell-sta/02-JumpListWorker.ps1` case uses the actual extracted
production worker, real SRW locking and Shell worker creation. Only the external
update operation and process-reference envelope are supplied by the harness. It
checks a refused batch with pending requests, subsequent independent admission,
and exactly one coalesced successor after admitted work. Gate watchdogs fail
explicitly. `Prepare-Sources.ps1` extracts current source, not a dated copy.

Normal final executable SHA-256:
`C2345B69A8656E6657EADAF6783BC9D8BBB058D32E58D910281209FFB14D3DFA`.
Boundary-instrumented qualification executable:
`06663338B63DDD2359D856E324315D8ADADE10DC1AD567287BE78BFFEFC5B7EB`.

## Static analysis and retained limits

**PASS for this change.** clang-tidy 23.1.4 and Cppcheck 2.22.0 completed on
`ClosedWindows.cpp` and `JumpListWorkerTests.cpp`, including the modified header
and generated production worker. The unchanged product baseline was analyzed
with both tools as well: six completed analysis executions, no timeout/crash or
reduced coverage. Windows x64/C++14/Debug configuration, actual MSVC/ATL
14.44.35207 and SDK 10.0.19041.0 headers for clang; official Windows/ATL/SQLite
models and local headers for Cppcheck. Configuration checks show only deliberately
omitted system headers, with no missing project include or parsing failure.

There is no new diagnostic. Existing product advisories compare identically
against the baseline; the helper's `_WIN32_WINNT` configuration warning also
exists in the unchanged header/baseline. No checks were suppressed and no code
was changed merely to satisfy an analyzer. Debug and qualification builds had
no new `/W4` warning. Modified PowerShell scripts parsed successfully. Previous
developments' separate REVIEW verdicts remain unchanged.

A provider already blocked after acquiring the mutex can still retain its worker
and process indefinitely. This change does not cancel that provider, kill a
thread, remove its live COM apartment or introduce a helper-process architecture.
After contention, a Jump List can remain stale until a later trigger, as allowed
by the existing skipped-refresh policy; spatial history is not discarded.

At the user's request, only this summary and durable source/tests are retained.
Temporary instrumentation, logs, build outputs and qualification packages are
removed after validation. No evidence archive or extra changelog entry is added.
