# Selection status CPU comparison

The retained change computes large filesystem-selection size totals directly
from the Shell folder's typed properties, avoiding construction of a spatially
ordered item array. The Shell view, selection actions and displayed strings are
unchanged. Unsupported contexts retain the original array path.

See [results and limits](results-2026-11-30.md). The complete Details workload
improved; the broader mixed-mode workload did not establish a global gain.

These optional experiments are outside regression discovery. Build distinct
Release reference and candidate executable/provider pairs with MSVC/NMAKE,
then run from CMD on the development host:

```cmd
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tests\experiments\selection-status-cpu\Run-ApplicationComparison.ps1 -ReferenceDirectory build\selection-status\reference -VM AgentWin11 -Scenario Details
```

`-Scenario Workload` selects the earlier mixed-mode selection workload.
`-Scenario Clicks` and `-Scenario Sort` reuse the existing spatial-click and
mixed-sort cases unchanged. `-Scenario Preview` performs eight complete-selection
Icon preview/cancellation rounds after warm-up, checking all 5,000 identities and
the focused identity. It includes normal exit in the process CPU interval.
The preview workload uses the regular filesystem Shell folder, not mixed sorting.
`-Scenario AutoPreview` invokes that same workload with automatic Icon placement.
It also verifies the requested placement after every preview and cancellation.
This is a distinct workload: the old published binary loses selection in free
placement and cannot pass that comparison's correctness controls. The launcher
does not patch that binary or weaken the failed free-placement assertions.
`-Scenario Procedure` repeatedly invokes FileSpacer's owned selection-update
timer synchronously on an unchanged selection. This last scenario measures
actual compiled application code but uses artificial requests, not user actions.
The launcher verifies the timer identifier against the source header.

All scenarios snapshot matching EXE/DLL pairs, alternate reference/candidate/
candidate/reference, record binary hashes and restore the original candidate
pair in `finally`. Target-file users are checked before replacing artifacts.
`-CandidateDirectory` optionally selects an existing candidate EXE/DLL pair.
The original checkout pair is backed up independently and restored even when
the selected candidate comes from another directory.
Owned Stress staging files are removed afterwards. An optional alternative
directory supports the existing balanced three-arm sequence. Host mouse and
keyboard are never used; input occurs in the dedicated VM.

CPU is FileSpacer's own user plus kernel process time, across all its threads.
The driver, other processes and waiting/descheduled time are excluded. Process
cycles are recorded separately; neither elapsed time nor a fixed performance
threshold is used as a score. OS/VM conditions can still affect CPU cost.

Details uses 5,000 local files, a prepared Details view and one warm-up outside
the counters, then 32 single-selection resets followed by native Ctrl+A.
The whole interval includes exact status checks, selected-count observations,
resets and normal application exit. Startup, fixture creation and the initial
mode transition are excluded. Per-selection intervals end when MSAA exposes the
exact selected count and formatted total. They include the application's work
serving those observations, and do not isolate the size routine.

Workload instead includes transitions and warm-up in Details, automatic Icons
and free Icons, with 18 measured full selections and three warm-ups. Procedure
uses three 64-request batches per mode, after preparing a full selection. Its
batch counters surround synchronous calls only; the separate whole interval
includes preparation, observations and normal exit. The shared test status
reader uses MSAA, not private control memory or product instrumentation.

Logs, snapshots and complete VM outputs remain under `build/selection-status*`
and `build/regression/vm-<id>`. Essential raw CSV/JSON data are committed in
`measurements`. Exploratory native probes were removed from discovery and their
sources retained, with verified hashes, in
`build/selection-status/investigation-tools`.
