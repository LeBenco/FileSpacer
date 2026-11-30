# Capture enumeration batching: rejected, 30 November 2026

The product capture loop remains unchanged. Reading 32 child identifiers per
`IEnumIDList::Next` call showed only a small procedure gain on Windows 11 and no
CPU gain on Windows 10. This does not justify the additional ownership and
partial-batch handling for this workload. No whole-application gain is claimed.

## Scope and reproduction

Reference: `2b75a64ceb34d7c2c39901d039043e08baabdcc9`. The unapplied
`batching.patch` preserves the final prototype in `src/ShellViewIcons.cpp`.
It uses zero context; inspect it before applying and use `--unidiff-zero` with
Git. No reference or candidate capture is simulated.

With the prototype applied, run the existing optional experiment from CMD:

```cmd
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tests\experiments\spatial-cpu\Run-CpuComparison.ps1 -Scenario Capture -ReferenceRevision 2b75a64c -VM AgentWin11
```

Use `-VM AgentWin10` for Windows 10. The launcher compiles both implementations
in one Release native test host and stages only its owned Stress files. The
real Shell view contains 5,000 files. After warm-up, seven alternating pairs
each perform 64 captures. Every capture must succeed; warm-up and the final
capture of every batch are checked byte-for-byte against the reference.
The 5,000-item set also exercises a final batch smaller than 32.

Calling-thread user plus kernel CPU isolates synchronous capture work;
test-process CPU and calling-thread cycles are also recorded. Readiness,
fixture creation, observations, output and explicit message pumping stay outside
the interval. This host is not `FileSpacer.exe`; SQLite, startup and actual
position application are outside the measurement. CPU accounting excludes
descheduled time and other processes, but machine conditions can still change
CPU cost. There is no elapsed-time score or installed performance threshold.

## Final measurements

Medians across the seven batches per arm; CPU is milliseconds per 64 captures.
Thread and process CPU medians happen to be equal in these samples.

| OS | Reference CPU | Batch CPU | CPU reduction | Reference cycles | Batch cycles |
| --- | ---: | ---: | ---: | ---: | ---: |
| Windows 11 | 796.875 | 781.250 | 1.96% | 3,134,478,877 | 3,094,574,048 |
| Windows 10 | 812.500 | 812.500 | 0.00% | 3,246,484,360 | 3,295,807,221 |

The Windows 11 difference is 0.244 ms per capture of 5,000 items; cycles fall
1.27%. Windows 10 cycles increase 1.52%. Individual paired samples vary, and
this limited experiment does not establish a general speed-up. A complete
application comparison was not pursued after this small, OS-dependent result.

Raw samples, medians, VM run identifiers and source hashes are in `measurements`.
An initial Windows 11 series is retained separately: it preceded correction of
an MSVC C4090 warning when adopting the returned Shell pointer. The final two
OS series use the corrected prototype and compile without that warning. The
initial series is not pooled with the final Windows 11 result.

## Contract, cost and validation

The [public Next contract](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-ienumidlist-next)
allows multiple identifiers and returns valid partial results with `S_FALSE`.
The prototype passes a fetched count, adopts all successful results before
checking cancellation, processes the final partial batch and frees remaining
owned identifiers on early returns. Failed calls do not expose valid entries.
At most 32 newly allocated identifiers remain outstanding, with two stack arrays
and additional result/count validation. Per-item position reads and stream
encoding are unchanged; batching does not remove those costs.

All three native runs passed exact byte comparison, incomplete-capture
preservation and cancellation before capture. They do not independently test
resource cleanup after cancellation midway through an outstanding batch. No
permanent regression case was added for a rejected product change.

Static analysis of the final prototype: **PASS**. clang-tidy and Cppcheck both
completed on `ShellViewIcons.cpp`, with its real project headers, for Windows
x64/C++14. clang-tidy used MSVC/ATL 14.44.35207 and SDK 10.0.19041 headers without
reduced ATL coverage and emitted no diagnostic. Cppcheck used the official
Windows/ATL/SQLite models; four style diagnostics matched the unchanged
reference (one calculation-precedence and three algorithm suggestions), with
no new diagnostic. Earlier work's REVIEW verdicts are not reclassified here.

The product source was restored byte-for-byte to the reference. Debug and
Release builds of the restored product completed without warnings. Local ignored
evidence under `build/capture-batch` includes the prototype source, baseline,
analysis commands/reports and build logs. Full native reports and prepared
executables are under `build/regression/vm-<run-id>`. Preserve these before
eventual worktree removal.
