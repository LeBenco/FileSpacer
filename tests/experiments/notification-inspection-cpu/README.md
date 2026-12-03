# T2 notification inspection qualification

## Decision

Rejected after qualification on 2 December 2026. Repeated presentation reads
exist, but their measured cost does not justify deferring the immediate spatial
checks. A smaller timer-rearming prototype also failed the complete-workload CPU
gate and was withdrawn. There is no production change, integration into main,
changelog entry or validated performance gain from T2.

Reference: `main`, `61efb4296a9aa547955a08b1af4ed7e400e22949`.
Branch: `codex/notification-inspection-cpu`. This work is independent of the
unmerged selection-delta prototype and the rejected T1 experiment.

## What the real application showed

Temporary Release probes counted accepted `CDBOSC_SELCHANGE` callbacks,
`scheduleStateSave`, its presentation inspection, automation notifications and
column synchronization. Thread user+kernel CPU (`GetThreadTimes`) and thread
cycles (`QueryThreadCycleTime`) were collected around the relevant procedures;
counter failures were zero. Probes and investigation runners were removed.

Two Windows 11 runs of the existing 5,000-file selection workload each produced:

| Observation, entire application lifetime | Count |
| --- | ---: |
| Accepted selection callbacks | 145,050 |
| Calls to `scheduleStateSave` | 145,096 |
| Presentation inspections after initialization | 140,094 |
| Mode-change automation events | 1 |
| Column-change automation events | 0 |
| Handled broad view-change messages | 1 |

The inspection scopes accumulated approximately 278 and 292 million thread
cycles. The narrower measured workload intervals consumed approximately 80 and
84 billion process cycles. The inspection numerator includes startup/setup that
the process interval excludes, so these are attribution magnitudes, not a
matched-interval CPU percentage or a promised saving. Summed thread CPU for the
short inspection scopes was 109 and 219 ms; its coarse accounting and probe
overhead preclude interpreting that difference as an algorithmic change.

Thus the callbacks really are numerous, but the presentation queries are not a
material rendering bottleneck in this workload. Native calls, state transitions
and position recovery still require their immediate safeguards. Deferring them
would introduce behavior risk for a small theoretical saving.

The existing real-column case `37-colonnes/02-Fenetre` also passed on Windows 11
with the first instrumented reference. Across its two application processes it
produced 26 broad view-change handlers, 75 column synchronizations and 46 actual
fit attempts. The main window included eight mode events and fifteen column
events. This case covers preview/cancellation, header dragging, proportional
resizing, per-folder settings and classic/modern profile transitions. It did not
show an event storm justifying additional batching; not all these passes are
redundant.

## Smaller prototype and CPU comparison

Repeated timer rearming was also observable. The second probe run recorded
145,050 calls to the status-timer scheduler. A bounded prototype therefore kept
the existing nominal 100 ms quiet period while avoiding a `SetTimer` for every
callback: update the deadline immediately, check it at expiration and rearm only
for the remaining interval. Profile replacement cleared that deadline when
cancelling the timer. Selection generations, presentation inspection, save
scheduling and native column operations remained immediate and unchanged.

The prototype touched only `FolderWindow.cpp`, `FolderWindow.h` and
`FolderWindowViewState.cpp`. It is reconstructible at `a4366a67` (preceded by
`bca79e5d` and `7b54ae89`); `7d3a7679` withdraws it. The restored files were
checked byte-for-byte against the unchanged main checkout.

The actual, non-instrumented Release application/provider pairs were compared
in reference/candidate/candidate/reference order on AgentWin11. Each run used
5,000 files, Details and automatic/free Icons, six measured native Ctrl+A actions
per mode plus warm-ups, resets, observations and normal closure. Process
user+kernel CPU and process cycles include every application thread through
normal exit. They exclude fixture creation and initial opening, as defined by
the reused `selection-status-cpu/03-ApplicationCpu.ps1` workload. Driver CPU and
elapsed time are not performance metrics.

| Arm / run | Process CPU, ms | Process cycles |
| --- | ---: | ---: |
| Reference 1 | 20,265.625 | 81,161,557,195 |
| Candidate 1 | 25,265.625 | 101,238,549,157 |
| Candidate 2 | 20,078.125 | 80,561,325,683 |
| Reference 2 | 21,343.750 | 84,769,599,068 |
| Reference mean | 20,804.688 | 82,965,578,132 |
| Candidate mean | 22,671.875 | 90,899,937,420 |

Observed mean CPU increased 8.975%, and cycles increased 9.563%. Individual
passes vary substantially; these four runs do not establish a universal 9%
regression. They do establish that this experiment has not demonstrated a
consistent whole-workload improvement. No pass was excluded. A narrower
procedure result or a favorable subphase cannot override that failed gate.

Reference EXE SHA256:
`9E22DEAF0DB6E0CD105769623423AB90D6A92E156180DE9C12877C3B50405CFC`.
Candidate EXE SHA256:
`6BB23E343DFC4967B91BD9F57621F6787C97966D1A05B5E4D5B923B05BFEDAF8`.
Shared provider SHA256:
`B3FB19D53B6F6BC903DBE532D56A22FFDD2C8D64265F80FB644B82B3E8539ED7`.

## Validation and retained material

- Prototype Debug and Release builds passed, without new MSVC `/W4` warnings.
- Windows 11: both attribution workloads, the real column case and all four
  non-instrumented CPU runs passed. The CPU cases check actual selected counts
  and formatted status values; their formatted-size assertions are not a raw
  byte-total oracle.
- Windows 10, Debug candidate: `13-preferences/11-StatutSelection` and
  `28-apercu-affichage/01-Apercu` passed, including native/mixed status updates and
  the preview case's exact selection/focus, position and cancellation checks.
- All nine VM executions returned PASS, runner exit zero, restored test state,
  unchanged production state and no cleanup errors. No host UI was controlled.
- Static analysis: **PASS** for the three prototype files. clang-tidy 23.1.4
  analyzed both changed translation units and the changed header with real
  MSVC/ATL 14.44.35207 and SDK 10.0.19041.0 headers, Windows x64/C++14/Debug
  configuration. Cppcheck 2.22 covered the same local code using the official
  Windows, ATL and SQLite models. Both tools completed; comparison with main
  found no new diagnostics, parsing failure or ATL coverage reduction.

Broader range/clear, sort/group workloads and a second CPU comparison on Windows
10 were not pursued after the CPU gate failed. No batching of those paths was
implemented. The native settings/persistence helpers were unchanged, so their
standalone native test was not rerun. No permanent regression case was added.

Only this summary and the small prototype/withdrawal history are retained. Raw
VM reports, binary pairs, generated helpers, fixtures, probe sources and local
build outputs were removed. The worktree is retained; main and other worktrees
were not modified. No installer, merge, push or release was performed.

API declarations were checked against the installed SDK and official Microsoft
contracts: [GetThreadTimes](https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-getthreadtimes),
[QueryThreadCycleTime](https://learn.microsoft.com/en-us/windows/win32/api/realtimeapiset/nf-realtimeapiset-querythreadcycletime),
[GetTickCount64](https://learn.microsoft.com/en-us/windows/win32/api/sysinfoapi/nf-sysinfoapi-gettickcount64)
and [SetTimer](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-settimer).
