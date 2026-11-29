# Spatial CPU comparison

Optional performance experiment, separate from regression tests. Run from CMD
on the development host; compilation uses the existing MSVC/NMAKE and native
test helpers. UI work runs only in the configured dedicated VM.

```cmd
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tests\experiments\spatial-cpu\Run-CpuComparison.ps1 -Scenario Capture
```

The launcher temporarily stages a case in the **Stress** suite and removes its
owned files afterwards. It reads `src/ShellViewIcons.cpp` from the requested Git
revision (default `3c898417`) using Git Bash. The reference is compiled alongside
the current production helper, with renamed entry points, in one Release test
process. The reference source is neither rewritten nor replaced with a model.
The real Shell host and isolated 5,000-file fixture are reused from the existing
reactivity experiment.

After warm-up, seven alternating pairs each execute 64 synchronous captures on
the same view. `GetThreadTimes` reports user plus kernel CPU time of the calling
thread; `GetProcessTimes` also reports all threads of that test process.
`QueryThreadCycleTime` supplies a finer complementary count. Cycles are reported
as cycles, never converted to milliseconds. Waiting for Shell readiness,
verification, output, sleeps and explicit message pumping are outside the batch.
Calls made by the procedure itself remain included. Exact output bytes, partial
capture and cancellation are checked separately. `capture-cpu.csv` contains raw
batch totals; divide by `calls` for the average cost per capture in each batch.

For the actual application, first build **distinct Release reference and
candidate binaries**, each with its matching provider DLL. When restoring older
source snapshots, invalidate the affected NMAKE outputs or update source
timestamps so the intended code is rebuilt. Keep the reference artifacts in a
separate directory, then run:

```cmd
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tests\experiments\spatial-cpu\Compare-Applications.ps1 -ReferenceDirectory C:\path\to\reference -CandidateDirectory C:\path\to\candidate
```

The application comparison saves the current Release artifacts, runs reference,
candidate, candidate, reference, and restores those artifacts in `finally`.
It never rebuilds a reference executable with current sources. Identical
executable hashes are rejected; each result records the binary SHA-256.

Each run explicitly disables auto-arrange and snap-to-grid in an isolated
3,000-folder spatial view, then verifies these free-placement flags before sampling.
It uses one warm-up block and three
measured blocks of 12 alternating stationary icon clicks. Process and UI-thread
CPU counters surround each complete block. The driver, Explorer and other
processes are excluded. Shell code running inside FileSpacer is included.
Selection is verified once after each click and positions after each block. The fixed
600 ms cadence and 800 ms tail include the application's deferred save work;
these elapsed intervals are workload parameters, **not performance scores**.
`click-cpu.csv` reports CPU milliseconds and process cycles for each block, including
in-process handling of verification requests, rather than attributing them to
one procedure. `whole-workload-cpu.json` additionally measures from before the
warm-up through normal process exit (48 clicks, verification and closure).
This interval includes any work postponed beyond the fixed sampling tails.

Counters exclude time spent descheduled, sleeping or waiting. CPU frequency,
cache pressure and VM conditions can still affect CPU cost. Compare alternating
samples on the same machine and report their spread. Windows CPU accounting has
finite granularity; batch measurements reduce its effect. Do not infer a
percentage for every folder or turn these results into a default test gate.
For short, separated bursts, CPU milliseconds may remain zero even though the
cycle counter advanced. Use the recorded cycles to examine these small blocks,
and the longer complete-workload interval as an additional CPU-time check.

Reports use the existing `build/regression/vm-<id>/output/regression/90-spatial-cpu/`
layout. Application comparison logs and binary snapshots are retained under
`build/spatial-cpu-<id>/`.

The restoration experiment compares canonical position merging and the combined
capture, merge and preparation stages on the same native 5,000-item view:

```cmd
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tests\experiments\spatial-cpu\Run-CpuComparison.ps1 -Scenario Restore -ReferenceRevision 1c85c8f9 -VM AgentWin11
```

It loads the reference merge implementation from the requested Git revision.
Both arms use the current capture and preparation implementations, so the
comparison isolates the merge change. Seven alternating pairs per stage execute
16 calls per batch; `restore-cpu.csv` records CPU time and thread cycles. Warm-up,
readiness, output and verification stay outside the intervals. Every batch must
produce the exact original identity/coordinate bytes; the combined stage must
also produce an empty move plan for this already positioned view. Native position
application, SQLite and application startup are outside this measurement.
