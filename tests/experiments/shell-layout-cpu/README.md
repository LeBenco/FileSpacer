# Repeated Shell bounds qualification, 3 December 2026

## Decision

Do not add a rectangle cache. The lower-priority observation in the Tablacus
audit is real, but duplicate bounds requests were rare and their synchronous
cost was negligible in the measured workloads. No behavior-changing prototype
was justified. This is a FileSpacer-local finding, not a demonstrated technique
transferred from Tablacus.

Baseline: `main`, `61efb4296a9aa547955a08b1af4ed7e400e22949`.
Branch/worktree: `codex/shell-layout-cpu`, `worktrees/shell-layout-cpu`.
No other worktree, main source or changelog was changed.

## Measurement

A temporary probe in `ShellViewHost.cpp` classified each `setBounds` call as
the first since host initialization, identical to the preceding requested
rectangle, or changed. Initialization reset the observation. No call to
`SetWindowPos` or `IExplorerBrowser::SetRect` was skipped. The normal Windows 11
redraw workaround and column processing remained unchanged.

The probe measured calling-thread user+kernel CPU with `GetThreadTimes` and
cycles with `QueryThreadCycleTime`. The existing process-counter helper measured
all FileSpacer threads from process creation through normal exit. Driver CPU and
elapsed time were excluded. There were no counter failures.

One isolated workload ran on each dedicated VM, AgentWin11 (26100) and
AgentWin10 (19045), using the same instrumented Release executable. Each used
300 files and three profiles: modern Details, Details with column filling, and
free Icons. Each profile was opened twice, with 16 real alternating-width
resizes per process (+120 pixels, then original width), flushing pending native
paint after each action. Initial mode setup and saved-folder reopening are both
included. There were six complete application lifetimes and 96 real resizes per
Windows version; no duplicate size messages were injected.

| Observation | Windows 11 | Windows 10 |
| --- | ---: | ---: |
| First calls since initialization | 7 | 7 |
| Consecutive identical-rectangle calls | 6 | 6 |
| Changed-rectangle calls | 95 | 95 |
| Identical-call thread cycles | 548,901 | 2,112,400 |
| All process cycles, complete lifetimes | 31,801,721,261 | 42,227,943,737 |
| Identical-call cycles / process cycles | 0.00173% | 0.00500% |
| All process user+kernel CPU, ms | 8,093.750 | 10,578.125 |

Each process had just one duplicate. The extra first-call classification comes
from an Icons profile recreation. Identical-call thread CPU accumulated zero
counter ticks on both systems: that means below the useful resolution of these
short scopes, not zero CPU cost. Cycles are complementary observations and were
not converted to milliseconds.

These are attribution results with probe overhead, not an optimized/reference
comparison. Synchronous scopes do not isolate deferred rendering work, and the
cycle ratios are not a predicted CPU saving or a universal upper bound. No
whole-application improvement has been demonstrated. A cache with additional
invalidation, failure and reentrancy rules is not justified by this evidence.

## Validation and retained material

- Instrumented Release build passed without MSVC `/W4` warnings.
- Both real-application VM workloads passed: requested outer dimensions,
  actual item counts, exact selected identities and focus, unchanged free icon
  positions and correctly filled Details columns.
- Both VM runners returned zero with PASS, restored test state, unchanged
  production state and no cleanup errors. No host UI was controlled.
- No production variant was implemented. The only modified C++ source was
  restored byte-for-byte to the unchanged main checkout. No C++ modification is
  delivered, so no additional Debug build, clang-tidy/Cppcheck verdict or wider
  regression pass is claimed or required for this documentation-only result.
- No ABBA comparison or permanent regression case was added: the prerequisite
  attribution did not expose a material avoidable path.

Instrumented EXE SHA256:
`33DC77728760C4F02CB6391BD39051D7C51865979A0832F4C6149312729EA24B`.
Only this summary is retained. Temporary probes, scenario, generated helpers,
raw VM reports and local build outputs were removed. The worktree remains;
there was no merge, push, installer or release.

Declarations and public contracts were checked in SDK 10.0.19041.0 and Microsoft
documentation for [IExplorerBrowser::SetRect](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-iexplorerbrowser-setrect)
and [SetWindowPos](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwindowpos).
