# Cumulative application CPU comparison, 1 December 2026

The final comparison measures the actual FileSpacer process with all retained
performance changes enabled. The fixed workload mix uses **11.3% less CPU in
Icons and 7.9% less CPU in Details** than the reference. These are estimates for
the workloads below, not universal view speedups or elapsed-time improvements.

The reference executable has the product source of `v1.6.1` (`3c898417`);
`measurements/reference-source-proof.json` preserves its source/build provenance.
The final candidate's production tree is `37a7e175`, with the complete-selection
proof included. Temporary profiling probes were removed before its normal
Release build. Subsequent experiment/documentation changes do not change that
production tree. Executable and provider hashes are recorded in the protocol
and every run summary.

## Protocol and complete workloads

Windows 11 dedicated VM, Release x64, MSVC/NMAKE. Each scenario has two balanced
reference/candidate/candidate/reference blocks: eight clean successful runs,
four observations per arm, 32 runs overall. The second block was added to every
scenario to examine the variation already seen in the earlier comparisons.
Both blocks are retained; neither the better block nor the best runs are chosen.

| View / complete workload | Reference CPU, ms | Final CPU, ms | CPU reduction | Cycle reduction |
|---|---:|---:|---:|---:|
| Icons: 48 free-placement clicks | 3,656.250 | 3,578.125 | 2.1% | 2.9% |
| Icons: eight automatically arranged preview/cancellation rounds | 1,929.688 | 1,375.000 | 28.7% | 20.5% |
| Details: 24 column sorts and 24 reset sorts | 14,875.000 | 14,281.250 | 4.0% | 2.1% |
| Details: 32 large selections and single-selection resets | 1,507.813 | 812.500 | 46.1% | 49.3% |

The cells are arm medians of **whole-process user plus kernel CPU through normal
exit**, across all application threads. CPU in the driver, other processes and
descheduled/waiting time is excluded. Cycles are complementary observations and
are never converted to time. OS conditions can still affect CPU cost.

Clicks uses 3,000 folders with exact target and unchanged-position checks. Sort
uses 2,048 mixed files/folders, changing among Name, Date and Size and checking
native order/grouping. The two selection/preview workloads use 5,000 local
files. Preview verifies the requested arrangement, every selected identity and
the focused identity. Details verifies the exact count and byte total after
native Ctrl+A. Startup and initial setup are outside each interval; clicks and
sorting include their specified warm-ups, while preview and Details do not.
All include observation/verification work served by the application and normal
close. No pending work is discarded by stopping the counter at an early UI state.

## One cumulative estimate per view

For each arm, sum the CPU medians of the two predeclared workloads of a view,
then compute `100 * (1 - final / reference)`. No percentages are added, and no
native-host or isolated-procedure timings enter this application total.

| Fixed view workload mix | Reference CPU, ms | Final CPU, ms | CPU reduction | Cycle reduction |
|---|---:|---:|---:|---:|
| Icons: clicks + automatically arranged previews | 5,585.938 | 4,953.125 | **11.3%** | 8.8% |
| Details: sorting + large selections | 16,382.813 | 15,093.750 | **7.9%** | 6.6% |

The two blocks separately give Icons 7.0% / 14.3% and Details 7.5% / 7.9% CPU
reductions. Icons has appreciable variation; an order of magnitude of about 10%
is more appropriate than a precise general percentage. Details is about 8% for
this workload mix. The weights come from the specified operation counts, not
from an assumed distribution of every user's activity. All retained changes
are enabled, but these complete workloads do not exercise every optimized branch.

The earlier 12-run comparison remains in the unprefixed measurement files. Its
candidate predates the last complete-selection proof. In particular its sorting
estimate was larger, producing a provisional Details mix near 16%. The final
two-block estimate above supersedes that provisional figure; the old data is
neither deleted nor pooled with a different candidate binary.

## Exclusions and interpretation

The old executable fails the free-placement preview correctness control, keeping
4,942 selected items instead of 5,000. That failed workload is excluded. The
automatically arranged preview is a separate valid workload using the same
selection/focus checks. Neither the old binary nor its failed assertions were
patched to obtain a comparison. The final candidate also passes the complete
free-placement preview independently; that correctness control is not pooled
into the cumulative score.

The roughly 85–90% savings in the native complete-selection restoration function
have a different scope. The previous roughly 3% complete free-preview result
also compares a different reference/candidate pair and workload. Neither can be
added to or substituted for the cumulative application figures above. See
[the native proof results](../selection-restore-cpu/proof-results-2026-12-01.md)
and [the remaining preview CPU attribution](../icon-preview-cpu/README.md).

`measurements/final-*-summary.json` records every final run identity, executable,
provider and case-source hash, raw-file hashes and arm medians. `final-views.json`
and `final-view-blocks.json` preserve the aggregation. `final-plan.json` and
`final-confirmation-plan.json` preserve the protocol and its amendment. Raw CSV
and JSON bytes are kept unchanged across checkouts. Full deployment, VM, build
and analysis evidence remains in the verified development archives.

The [source review](safety-review-2026-12-01.md) records the retained safeguards.
All 150 planned unique functional cases are validated: 75 per Windows version,
including native persistence, state recovery, mouse capture/cancellation,
activation, view changes and mixed sorting. The initial matrix had one desktop
prerequisite blocker on Windows 10; its identified foreign windows were minimized
before successful unchanged-case follow-ups. See [the validation record](validation-2026-12-01.md).
This is a targeted application regression selection, rather than a full catalog run.
