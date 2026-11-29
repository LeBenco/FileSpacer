# Mixed-sort CPU comparison

See [measured results and rejected variants](results-2026-11-29.md) for the
scope of each result. The retained application-workload gain is substantially
smaller than the isolated hot-comparator gain.

Optional performance experiment, outside regression discovery. Run from an x64
MSVC CMD prompt with the application and provider DLL already built in Release:

```cmd
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tests\experiments\mixed-sort-cpu\Run-CpuSortComparison.ps1 -ReferenceDirectory build\mixed-sort\reference -VM AgentWin11
```

The reference directory must contain the unchanged reference `FileSpacer.exe`
and its matching `FileSpacerFolder.dll`. The launcher snapshots both pairs,
rejects identical pairs, runs reference/candidate/candidate/reference in the
dedicated VM, and restores the candidate artifacts in `finally`. No product
build or host UI interaction occurs. The existing regression transport prepares
the temporary Stress case and C# helper; owned staging files are removed after
the comparison. Snapshots and logs remain in `build/mixed-sort-cpu-<id>`.

An optional `-AlternativeDirectory` adds a second candidate and uses the balanced
order reference/alternative/candidate/candidate/alternative/reference. All arms
use complete executable/provider pairs; the primary candidate is restored to
the normal Release output after the comparison.

Each isolated application displays 2,048 alternating folders/files in Details
with mixed sorting enabled. Names, modification times and file sizes have
different known orders. Each column has a warm-up block followed by three
measured blocks of two direction changes. Every change verifies the complete
primary order; Size also verifies that folders without sizes stay at one end.
Before each target sort, the workload switches to a different column, verifies
that order and allows deferred state saving to settle. This exercises column
changes as well as reversals. Reset calls stay outside the synchronous target
interval. The complete block includes two resets and two target sorts, plus
their observations; its cost per target therefore includes that preparation.

`GetProcessTimes` measures user plus kernel CPU of FileSpacer, including its
provider and in-process Shell workers. UI-thread CPU and process cycles are
reported alongside it. The PowerShell driver, Explorer and time descheduled or
waiting are excluded. CPU spent by FileSpacer serving the order observations
and deferred state saves is included: this measures the sorting workload, not
exclusive time inside `CompareIDs`. Separate `SynchronousSortCpuMs` and
`SynchronousSortCycles` counters surround only the `SetSortColumns` call, after
acquiring the view interface and before observing the result. They include CPU
on all FileSpacer threads during that call, not just the comparator. Work
continued asynchronously after the call appears only in the complete block.
A fixed 500 ms tail admits deferred work;
it is a workload parameter, never a performance score. Normal application exit
is required. Warm-up, startup and fixture creation are outside the reported
blocks. Do not interpret this as an opening-time or whole-application gain.
`whole-sort-cpu.json` additionally spans all 24 target sorts, 24 reset sorts,
warm-up, observations and normal exit. Work postponed past a sampling tail is
included in that second interval.

CPU frequency, cache pressure and VM conditions can affect CPU cost. Compare
the alternating runs and their spread; no performance threshold is installed
in the regression suite. Raw `sort-cpu.csv` reports are collected beneath
`build/regression/vm-<id>/output/regression/90-mixed-sort-cpu/01-CpuSort`.

## Comparator procedure

```cmd
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tests\experiments\mixed-sort-cpu\Run-ProcedureCpu.ps1 -VM AgentWin11
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tests\experiments\mixed-sort-cpu\Run-ProcedureCpu.ps1 -VM AgentWin11 -Capacity
```

This separate experiment loads the production provider into an owned native
Shell host. It is a real Shell view, but the measured process is the test host,
not FileSpacer.exe. The launcher extracts the unchanged `CompareIDs` body from
the reference revision (default `0c06a2be`); it queries the real native folder,
using the same child identifiers as the current provider. No filesystem or
comparison results are simulated.

After warm-up, seven alternating pairs per column measure 1,048,576 comparisons
per batch in one process. CPU counters surround only the call loop, HRESULT
decoding and an exact sign check against the fixture's known values. Readiness,
enumeration, output and message pumping remain outside. Thread CPU and thread
cycles isolate the calling thread; process CPU includes the host's other
threads. `procedure-cpu.csv` records batch totals, not per-comparison values.
The larger batch reduces the effect of Windows' coarse CPU-time accounting on
the short Date and Size comparisons. Earlier samples explicitly retain their
original 131,072-call batch size.

Capacity mode uses 9,000 items, short batches and one pair per column to check
correct results beyond the cache's entry limit. It is a correctness check, not
a performance sample. Registration and the test junction are restored after
normal exit. Staging uses `90-mixed-sort-procedure` in the optional Stress suite
and is removed afterwards. The application experiment above remains necessary
to verify any gain in FileSpacer's real sorting workload.
