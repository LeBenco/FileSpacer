# Selection restoration CPU experiments

Optional performance experiment, excluded from regression discovery, preparation
and execution. It uses the existing real Shell host, native helper compiler,
isolated 5,000-file fixture and dedicated VM transport. It is not a performance
threshold or a second test runner.

From CMD in this checkout:

```cmd
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tests\experiments\selection-restore-cpu\Run-Comparison.ps1 -VM AgentWin11
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tests\experiments\selection-restore-cpu\Run-Comparison.ps1 -VM AgentWin10
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tests\experiments\selection-restore-cpu\Run-Comparison.ps1 -VM AgentWin11 -ReferenceRevision 33c1f745 -Scenario UnchangedAll
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tests\experiments\selection-restore-cpu\Run-Comparison.ps1 -VM AgentWin11 -ReferenceRevision 33c1f745 -Scenario UnchangedPartial
```

Run these commands sequentially: the owned staging directory is shared. The
launcher rejects an occupied directory and removes only its own staged files.
The requested baseline defaults to `22ffd8bd`. Git Bash supplies its unchanged
`ShellViewSelection.cpp`; only public symbol names are changed by preprocessor
macros to link the original and current bodies into the same Release host.
MSVC/NMAKE and the existing helper build perform all compilation on the host.

`Restore` remains the default scenario. `UnchangedAll` retains all 5,000 selected
items, and `UnchangedPartial` retains 2,048 selected items out of 5,000. These
additional cases use the same host, counters and alternating pairs. They also
cancel during restoration and verify that the pending snapshot is consumed
without changing membership. See [complete-selection results](proof-results-2026-12-01.md).

The actual view mode is queried after applying each requested Icon/Details mode.
An actual production snapshot contains 2,048 selected identities out of 5,000.
Each of seven alternating pairs performs 32 restorations with one of these
preconditions: one desired item deselected, one desired item replaced by an
unwanted item, or one unwanted item added to the desired set. Reset commands
are executed through
[IShellView::SelectItem](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-ishellview-selectitem).
Exact membership of all 5,000 items and the focused identity are verified after
each batch. Duplicate snapshots must keep the original fallback semantics;
cancellation consumes the pending snapshot without changing selection.

`GetThreadTimes` measures calling-thread user plus kernel CPU, and
`GetProcessTimes` measures all threads of the native host. `QueryThreadCycleTime`
is complementary and is never converted to time. Procedure counters bracket
each synchronous production restore, including its COM calls and cleanup. The
coarser complete block also includes snapshot copies, resets and counter-query
overhead. Fixture creation, navigation, mode setup, warm-up, assertions, output
and explicit message pumping are outside the measured block. No elapsed-time
score is used. Short per-call CPU intervals have coarse accounting; retain the
block and cycle results when interpreting procedure medians.

This is the actual production function in a real Shell host, **not the full
FileSpacer process or a complete user workload**. It does not measure application
startup, slow-provider waiting or a general application performance gain.
The scenarios reach different restoration branches; their percentages must not
be added together. The current snapshot/view contract and all
public selection/focus operations stay unchanged.

Results are under `build/regression/vm-<id>/output/regression/98-selection-restore-cpu/`.
Preserve the CSV, package identities, logs and static-analysis results with the
development evidence before removing the worktree.
