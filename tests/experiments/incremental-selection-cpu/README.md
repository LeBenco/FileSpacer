# Public selection snapshot prototype — 2 December 2026

## Decision

Do not adopt this variant. Reusing selected-item sizes works, but matching public
snapshots costs more application CPU than the property reads it avoids in the
measured workload. This rejects the tested implementation, not every possible
incremental algorithm.

Worktree: `worktrees/incremental-selection-totals`.
Branch: `codex/incremental-selection-totals`, based on `61efb429`.
Prototype source: commit `899efe30`; withdrawal: `ed5f5113`.
The branch tip restores production sources exactly to the base. Main, the native
Shell view, the private selection accelerator and the changelog are unchanged.
Nothing was merged or published. The worktree remains available.

## What was prototyped

The public-snapshot design A from the
[Explorer++ audit](../explorerplusplus-cpu-audit/README.md), without discovering or
subclassing another Shell child control. `FolderWindow.cpp`, `FolderWindow.h` and
an experimental `SelectionTotals.h` were the only production files involved.

For selections of at least 128 items, enumerate owned relative PIDL identities,
match the preceding retained large snapshot, query `PKEY_Size` for additions and
add/subtract retained values. Distinguish unknown sizes from known zero. Scope
values to the live view, invalidate on content notifications, refresh and view
changes, and reset on navigation/destruction. Restrict reuse to direct fixed-drive
filesystem paths, with the original calculation as fallback. Retention was bounded
at 8,192 entries and 2 MiB of accounted key/value payload; map/allocator overhead
was additional. A smaller selection did not immediately discard the last large
snapshot, so complete-selection/reset cycles could reuse it too.

A temporary Debug trace confirmed actual reuse: 129 entries initially queried;
removing one reused 128 and queried zero; adding it back reused 128 and queried
one. Content notifications invalidated the values. The code still enumerates and
matches every selected identity. The trace and its counters were removed before
the final Debug build and analyses.

## Actual application CPU comparison

Standard MSVC x64 Release `/O2 /MT /W4 /guard:cf`, C++14, native Details view,
mixed sorting disabled, isolated `/test` fixtures in AgentWin11. Existing
regression transport and application CPU counters were reused; no host input.

Create 5,000 files of `1 + i % 127` bytes, total 318,120 bytes. Warm up a complete
selection, then measure:

1. 32 remove/re-add cycles for the first file while retaining 4,999 other files.
2. 32 single-selection reset / native Ctrl+A cycles.
3. Normal application exit, included in the whole-workload result.

Each transition checked native selection count and the status representation
formatted by `StrFormatByteSizeW` from the expected byte total. That display is
rounded: this is not an independent byte-exact observation of an internal sum.
Startup, initial enumeration, mode change and warm-up were outside the interval.
The recurring matching, copying, cache maintenance, notifications, native calls,
rendering, observations and close were inside it.

`GetProcessTimes` sums FileSpacer user and kernel CPU over all its threads. Driver
CPU, other processes, waiting and elapsed time are excluded. Process cycles were
also collected. Balanced sequence: reference, candidate, candidate, reference.

| Arm | Small-delta CPU ms | Full-reset CPU ms | Whole CPU ms | Whole process cycles |
| --- | ---: | ---: | ---: | ---: |
| Reference A1 | 828.125 | 906.250 | 1,828.125 | 7,418,428,488 |
| Candidate B1 | 1,000.000 | 906.250 | 2,031.250 | 8,337,702,858 |
| Candidate B2 | 953.125 | 906.250 | 1,968.750 | 7,890,980,773 |
| Reference A2 | 812.500 | 828.125 | 1,765.625 | 6,905,680,642 |
| Reference mean | 820.313 | 867.188 | 1,796.875 | 7,162,054,565 |
| Candidate mean | 976.563 | 906.250 | 2,000.000 | 8,114,341,816 |

Relative to the reference mean: **19.0% more CPU** for small deltas, **4.5% more**
for complete-selection/reset cycles, and **11.3% more** for the whole workload.
Whole-process cycles increased about 13.3%, supporting the CPU-time result.
These are consumed CPU-time changes, not instantaneous CPU-utilization points
or general rendering percentages. Two runs per arm support rejecting this
variant; they do not establish a universal performance bound.

Measured EXE SHA256:

- Reference: `BC6A20893F3591B35D7E72FFCDC68EE0D5C79B5E1B802C26220BE51F2113F902`.
- Candidate: `8B6BFFDCB6E15F329B751D46D126ADE78C1EE045B2DB81DC01B30B6A35597F54`.
- Both provider DLLs: `BD3402472B83688DAF3345611C06EA6409625E0F3ABBC35CDEA6FE5D316AC144`.

The measured variant preceded removal of Debug-only tracing and dead diagnostic
counters. Release excluded the tracing; the final source was rebuilt/tested in
Debug and statically analyzed, but was not rebenchmarked in Release after cleanup.
No claim is made for an unmeasured replacement binary.

All four CPU runs passed and exited normally. Useful run identifiers, in order:
`db077e43ddba4cfebfb891f501640de6`, `e887a46c6677489ba719e80069ab1778`,
`fe8205c747b149e9ae5d16f182218628`, `bb2b29a2ed0b455aab5b1798bef9add0`.

Fewer property calls therefore did not imply lower application CPU. PIDL copying,
hashing, allocation, lookup and a full removal scan are additional work. Their
individual shares were not profiled, so attributing a precise fraction to any
one of them would be speculation. More elaborate matching or private callbacks
were not justified by this result.

## Functional qualification and preserved failures

A final targeted Debug run passed on the actual application: 129 selected files,
128-entry overlap/re-add, selected-file growth from 1,024 to 65,536 bytes, shrink
to zero, rename, delete, same-name replacement with a different size, exact final
selected paths and normal process exit. Content changes were observed without
forcing Refresh. Run: `37114e1b4a974356b19ed83aaee993d6`.

Earlier failures are not superseded by an implied broad PASS:

- Initial deletion assertion expected 128 retained selections. The actual view
  had zero selected items and the status agreed. The unmodified reference also
  cleared selection on deletion (`aa73c4fadc2a4a84800e81547917b9b3`). The targeted
  test was corrected to observe that state, then explicitly select the remaining
  files as a separate action.
- A longer replacement/sort/mode sequence lost selection. Removing the mode change
  located the loss after the direct public sort operation. The reference reproduced
  zero selected items in the same content/sort sequence. Its diagnostic forced
  status recalculation for content changes because it has no new content watcher;
  it was not a baseline automatic-freshness PASS. The reference's minimal mode-only
  experiment did not clear selection: the preceding sequence matters. The deeper
  cause of this pre-existing/direct-automation interaction was not established.
  Mode/refresh preservation is therefore **not qualified** by this experiment.
- Some provisional exit assertions failed although runner cleanup recorded exit
  code zero. Holding a process handle before close, as the existing CPU benchmark
  does, made the final targeted check pass (`waited=True`, `exit=0`). No crash or
  nonzero application exit was recorded. Do not interpret these driver assertions
  as confirmed product crashes or turn their runs into PASS.

All collected VM results reported restored test state, unchanged installed
production data and no cleanup errors. The full regression suite, Windows 10,
virtual/network-provider fallbacks, hidden-status overhead, grouping and a wider
mode/refresh matrix were not qualified: the CPU gate rejected the implementation
before adoption. No permanent regression case was added for a withdrawn prototype.

## Build and static analysis

Reference and candidate Release builds passed. Final prototype Debug build passed
with no `/W4` warning. The initial prototype build's ATL-pointer conversion error
at the `ILIsChild` macro was corrected before the successful builds and CPU runs.

**Prototype static-analysis verdict: REVIEW.** Both tools completed independently
on `FolderWindow.cpp`, covering the modified `FolderWindow.h` and new
`SelectionTotals.h`, with a comparison against original sources:

- clang-tidy 23.1.4: Windows x64/C++14, Debug/CRT/CFG macros, real MSVC and ATL
  14.44.35207 plus SDK 10.0.19041.0 headers. Checks: `clang-analyzer-*`,
  `bugprone-*`, `performance-*`; modified headers included in the diagnostic filter.
  No ATL crash or reduced analyzer coverage. New advisories concern the required
  message-handle cast, adjacent convertible parameters and widening the constant
  2 MiB expression. They are optimization/style cautions, not established defects;
  no source changes were made solely to silence them.
- Cppcheck 2.22: win64/C++14, corresponding macros, exhaustive checks and official
  `windows`, `microsoft_atl`, `sqlite3` models; local headers without full SDK/STL/ATL
  preprocessing. No local parsing or unknown-macro failure was found. New reports
  concern the unsigned pass-wrap guard (cross-call false positive) and a C-style
  cast inside the SDK macro. Existing mutex-release and other diagnostics were
  also present on the reference and were not reclassified as new defects.

No new confirmed defect remained from these analyses; the new advisories retain
REVIEW under project policy. No modified header was left unanalyzed. No static
analysis correction was necessary. The current branch tip contains no production
C++ difference from the base, and the rejected prototype has no changelog entry.

Only this useful summary and the prototype/withdrawal commits are retained.
Temporary probes, staging cases, binary snapshots, copied sources and raw logs
were removed after extracting these results. No evidence archive was created.
