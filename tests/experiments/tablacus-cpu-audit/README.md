# Tablacus Explorer CPU audit, 2 December 2026

## Result and scope

Two bounded FileSpacer opportunities deserve qualification: narrower native
option reads during partial restoration, then less repeated presentation
inspection when selection/view notifications arrive. Neither has a measured CPU
gain yet. The first is a small, low-cost candidate; the second has more potential
under notification-heavy workloads and a higher correctness cost. No large
rendering acceleration ready for direct adoption was found in the inspected
paths.

FileSpacer baseline: `main`, `16cababe28eae3682392692191f40549cbcdd8b1`.
The relevant hosting, settings, notification, column and view-menu sources were
also compared with `codex/jumplist-shutdown` at `267e1955`; they are identical.
That branch's unmerged shutdown work is not reported as integrated into main.
Other worktrees were not modified.

Tablacus revision inspected:
[`a16cf317efe7db0b7462089de7eb265ed257971f`](https://github.com/tablacus/TablacusExplorer/commit/a16cf317efe7db0b7462089de7eb265ed257971f).
Review covered the relevant paths in `TE/TE.cpp`, `TE/TE.h`, `TE/common.cpp`,
`TE/api.cpp`, `TE/objects.cpp`, and `Debug/script/{sync,sync1,syncb,ui,common}.js`.
This is a source/contract audit, not a benchmark of either manager. Tablacus was
not built or executed. No FileSpacer production code, test, API contract or
changelog is changed. Only this report is retained; no source dump, binary or
new investigation framework is added.

## Source evidence from Tablacus

All links are pinned to the inspected revision. These observations establish
mechanisms, not that Tablacus uses less CPU than FileSpacer.

| Mechanism | Source |
| --- | --- |
| Initial mode/flags supplied to ExplorerBrowser | [`GetInitFS` / `NavigateEB`](https://github.com/tablacus/TablacusExplorer/blob/a16cf317efe7db0b7462089de7eb265ed257971f/TE/TE.cpp#L6221) |
| Compare mode/size before writing | [`SetViewModeAndIconSize`](https://github.com/tablacus/TablacusExplorer/blob/a16cf317efe7db0b7462089de7eb265ed257971f/TE/TE.cpp#L10000) |
| Compare sort/group before writing | [`SetSort`](https://github.com/tablacus/TablacusExplorer/blob/a16cf317efe7db0b7462089de7eb265ed257971f/TE/TE.cpp#L10940), [`SetGroupBy`](https://github.com/tablacus/TablacusExplorer/blob/a16cf317efe7db0b7462089de7eb265ed257971f/TE/TE.cpp#L11051) |
| Selection callback arms delayed status work; other view events have separate handling | [`SetStatusTextSB`](https://github.com/tablacus/TablacusExplorer/blob/a16cf317efe7db0b7462089de7eb265ed257971f/TE/TE.cpp#L5796), [`Invoke`](https://github.com/tablacus/TablacusExplorer/blob/a16cf317efe7db0b7462089de7eb265ed257971f/TE/TE.cpp#L8825) |
| Layout locks defer work across tab operations | [`teUnlockUpdate`](https://github.com/tablacus/TablacusExplorer/blob/a16cf317efe7db0b7462089de7eb265ed257971f/TE/TE.cpp#L927), [script use](https://github.com/tablacus/TablacusExplorer/blob/a16cf317efe7db0b7462089de7eb265ed257971f/Debug/script/sync1.js#L440) |
| Mode-dependent view profile; direct control manipulation also exists | [`teGetFolderViewOptions`](https://github.com/tablacus/TablacusExplorer/blob/a16cf317efe7db0b7462089de7eb265ed257971f/TE/TE.cpp#L10915), [`OnViewCreated`](https://github.com/tablacus/TablacusExplorer/blob/a16cf317efe7db0b7462089de7eb265ed257971f/TE/TE.cpp#L9766), [`FixIconSpacing`](https://github.com/tablacus/TablacusExplorer/blob/a16cf317efe7db0b7462089de7eb265ed257971f/Debug/script/sync1.js#L1521) |

## Ranked remaining candidates

Benefits below are hypotheses about CPU work removed, not elapsed-time or
percentage claims. Costs include preserving behavior and qualifying the native
Shell on Windows 10/11. T1 is first by cost/risk; T2 has the larger conditional
benefit. Their possible gains must not be added together without a combined run.

| Order | Candidate and affected use | Plausible CPU benefit | Cost / confidence |
| --- | --- | --- | --- |
| T1 | Read only the native option fields needed by a partial restore. Opening a saved folder and cancelling a View preview. | Small per restoration; fewer COM queries and column-array allocations. A complete-workload improvement may be negligible. | Low / high confidence in excess reads, no measured CPU effect. |
| T2 | Keep notification reasons distinct and batch repeated presentation inspections. Large selection changes, Details column filling, bursts of native view changes. | Low to medium, conditional on actual callback multiplicity and measured inspection cost. | Medium / source path confirmed; frequency and savings unmeasured. |

### T1: partial restores still take a complete native snapshot

In [OnViewCreated](../../../src/FolderWindow.cpp), the early restoration requests
only `Mode | Flags`. [ViewMenuPreview::apply](../../../src/FolderWindowViewMenu.cpp)
also uses just those parts when returning to the original presentation.
However, [restoreOptions](../../../src/ShellViewSettings.cpp) unconditionally
calls `captureOptions`, which additionally obtains visible columns and every
column width, sort columns and grouping. It also queries `IColumnManager` again
even when no column write was requested.

Those reads do not contribute to deciding whether a mode/flags-only snapshot
needs its requested setters. Narrow probes, as used for individual settings in
the comparison project, motivate a scoped read mask or local targeted reads.
The broad capture used for persistence must remain complete. This is not a new
metadata cache.

Important constraints: an unread field must not be marked as freshly observed;
a failed getter must retain the existing setter/retry behavior; a mode change
may reset other fields and must retain the existing requested-field replay.
Keep partial snapshots and unsupported-provider behavior. Do not remove the
post-enumeration retry merely because early application normally succeeds.

Before adoption, count eliminated getters on the actual compiled path, then
compare whole-process CPU for saved-folder opening and complete preview/cancel
workloads. Inspect columns, sorting, grouping, exact selection/focus, icon
positions and persisted state after normal close/reopen. The existing
`06-etat-vue/01-Restauration`, `18-vue-shell-native/02-Persistance` and relevant
`28-apercu-affichage` cases provide functional coverage to reuse. A hot getter
loop alone cannot establish the value of this change.

### T2: the save timer does not coalesce all work before it

[OnStateChange](../../../src/FolderWindow.cpp) calls `selectionChanged` and then
`scheduleStateSave` for an accepted `CDBOSC_SELCHANGE`. The displayed status is
already coalesced by `TIMER_UPDATE_SELECTION`; the database write is already
coalesced by `TIMER_SAVE_STATE`. These are existing protections, not new gains.

But [scheduleStateSave](../../../src/FolderWindowViewState.cpp) inspects spatial
presentation, mode/size changes and possible layout recovery synchronously,
before arming the timer. Repeated callbacks can therefore repeat native queries
even when the eventual database save is singular. The audit does not assume one
callback per selected item: actual counts must be recorded.

Separately, [ViewCallback::Invoke](../../../src/ShellViewHost.cpp) maps mode,
order, folder and column changes, plus verb notifications, to the same
`MSG_VIEW_CHANGED`. Its handler runs both `scheduleStateSave` and
`synchronizeColumns`. With column filling active, the latter can recapture all
widths through [ShellViewColumns::synchronize](../../../src/ShellViewColumns.h).
The column helper already batches its own posted requests and skips unchanged
writes; this does not batch every automation notification entering the broader
handler.

The candidate is to preserve event reasons and consolidate only demonstrably
redundant inspections per live view generation. Selection-generation updates,
status correctness and existing immediate safety checks still happen when
required. Reuse existing dispatch and dirty-state machinery; copying longer
status timers would only defer work if the number of inspections stayed equal.

Do not merge enumeration readiness/completion serials, lose a mode/size
transition, publish a late view result, skip the final capture, or defer a
needed header/column interaction. Native calls are reentrant; invalidation,
post failure, owner closure and provisional recovery must remain sound. Replacing
the Shell callback with a private control hook is outside this candidate.

First instrument counts and CPU around the accepted callback, presentation
inspection and column pass. Exercise real Ctrl+A/range/clear, ordinary clicks,
mode/size changes, column filling and native sort/group commands. Reuse the
selection-status CPU workloads and the affected `18`, `28` and `37-colonnes`
functional cases. Do not adopt a batching change if callbacks are already rare,
or if batching reduces a helper's work but the complete application's CPU does
not improve.

## Already present or unsuitable for direct transfer

| Observation | FileSpacer conclusion |
| --- | --- |
| Avoid reapplying identical settings | Already in `restoreOptions`, `invokeDisplayCommand`, column application and other presentation helpers. No new gain from repeating that workstream. |
| Configure the initial view early | Saved mode/flags already reach initialization and `OnViewCreated`. Remaining post-enumeration restoration protects real reset/refill behavior. |
| Choose native presentation by mode | `profileForMode` already uses `FVO_DEFAULT` where eligible and explicit spatial capabilities elsewhere. Wholesale profile substitution can change placement/column behavior. |
| Suppress redraw around batches | Position application already batches with its qualified redraw guard. Extra suppression around mode/size changes was tried without benefit; do not repeat it solely because another project sends redraw messages. |
| Wait to group after sorting | No evidence here of fewer sorts or less CPU. A timer-based delay is not an atomic Shell update contract and can alter intermediate behavior. |
| Suspend or lazily create hidden tabs | A tab lifecycle is not the lifecycle of visible, spatial folder windows. No automatic suspension/recreation policy follows from this audit. |
| Replace the Shell view callback or manipulate its child list for scrolling, grouping or spacing | Outside the existing allowed control-access scope. Keep current public Shell operations and narrowly qualified exceptions. The script spacing formula is not a compatible replacement for FileSpacer's measured Explorer spacing. |
| Populate the view property cache | Custom label/folder-size columns do not prove that the ordinary size cache is populated, fresh or cheaper for selection totals. Do not replace typed property semantics or rerun the rejected generic filter cache on that assumption. |
| Use PIDL find-data shortcuts everywhere | The earlier filter experiment rejected that substitution. A source occurrence in another manager does not override whole-application measurements. |

A lower-priority FileSpacer-only observation is that `ShellViewHost::setBounds`
writes its content-window bounds and calls `IExplorerBrowser::SetRect` without
an equality guard. This is not a demonstrated Tablacus optimization:
`SetObjectRect` itself performs unconditional moves. Windows may already avoid
much of the unchanged-layout cost. Only pursue it if duplicate rectangles and
material CPU cost are observed; preserve the Windows 11 redraw workaround, DPI,
status-height changes and Details fitting. Do not add a rectangle cache merely
because a setter is visible in the source.

## Qualification and decision rules

Use the existing MSVC/NMAKE build and dedicated VM transport, with isolated
fixtures. Compare distinct matching EXE/DLL pairs in Release with balanced
reference/candidate/candidate/reference runs after warm-up. Measure the actual
application's user plus kernel CPU across all its threads through completion of
deferred work and normal exit (`GetProcessTimes`). Separately attribute calling
thread CPU with `GetThreadTimes`; thread cycles may complement it but are not
milliseconds. Exclude driver CPU and elapsed/descheduled time from CPU claims.

Use complete workloads before assigning priority from a procedure result. Keep
functional outputs exact and compare candidate versus current baseline, with
all already accepted optimizations enabled. If a candidate does not improve the
whole workload beyond observed variation, discard it. No percentage can be
inferred from a removed getter, fewer messages or another project's reputation.
Any eventual cumulative changelog figure must be recomputed against the chosen
historical reference; these hypotheses change none of the existing figures.

No build, UI test, CPU experiment, clang-tidy or Cppcheck run was performed for
this documentation-only audit. There is no new C++ delivery or static-analysis
verdict; earlier REVIEW verdicts remain unchanged. No runtime regression or
numerical gain is claimed.

The recommended first implementation experiment is T1 because it is narrow and
easy to reject if its benefit is too small. Count the T2 paths before designing
their batching; the native rendering/layout cost already identified in the
earlier preview attribution may still dominate both candidates.

## Checked public contracts

Classic Win32/Shell declarations were checked in the installed Windows SDK
10.0.19041.0 (`ShObjIdl_core.h`, `ShObjIdl.h`) and against Microsoft documentation:

- [OnViewCreated](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-iexplorerbrowserevents-onviewcreated): a supported point for pre-display modifications.
- [OnStateChange](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-icommdlgbrowser-onstatechange): selection changes have their own notification reason, without a promised per-item callback count.
- [IFolderView2](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nn-shobjidl_core-ifolderview2): separate public setting getters/setters and view property access.
- [SetRedraw](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-ifolderview2-setredraw): redraw control, not a documented transaction or CPU saving guarantee.
- [FOLDERVIEWOPTIONS](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl/ne-shobjidl-folderviewoptions): explicit positioning/ordering requirements instead of relying on the incidental effects of `FVO_VISTALAYOUT`.
- [SetRect](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-iexplorerbrowser-setrect): public browser bounds update, with an optional deferred-position handle; no equality-cost guarantee.
