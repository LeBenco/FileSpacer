# Explorer++ CPU audit, 2 December 2026

## Result

Explorer++ provides useful examples of retained item data, incremental totals and
targeted invalidation. Its most attractive selection optimization depends on
owning the list control and its item model. It is not a drop-in callback change
for FileSpacer's hosted Shell view.

A compatible adaptation is worth qualifying: derive changes between successive
public selection snapshots, retain valid size values and update the total from
those changes. Selection enumeration remains; only redundant property reads and
aggregation can be avoided. A second, narrower opportunity is property reuse
between readers in the existing mixed-sort provider. Neither has a measured CPU
gain, and neither is proposed as an unconditional new cache.

This source audit does not establish a larger gain than the two candidates in
the [Tablacus audit](../tablacus-cpu-audit/README.md). It identifies where a small
profiling experiment can settle that comparison before implementation.

FileSpacer baseline: `main`, `57781d04809d6cbf57eb0f7c06023878458692ba`.
The relevant `FolderWindow`, mixed-provider, host, filter and menu-icon sources
were compared with `codex/jumplist-shutdown` at `267e1955`; they are identical.
Unmerged shutdown work is not reported as integrated. No other worktree changed.

Explorer++ revision:
[`de422a0251e5736f65edac8d8b31e2f35ad60120`](https://github.com/derceg/explorerplusplus/commit/de422a0251e5736f65edac8d8b31e2f35ad60120).
Review covered the relevant browsing, item data, list, selection, column, sort,
filter, thumbnail, navigation and directory-update paths under
`Explorer++/Explorer++/ShellBrowser`, the icon fetcher and icon cache, and the
directory-watcher abstraction/factory. Explorer++ was not built or run.
Only this report is delivered; no source dump, binary, new test framework or
changelog entry is added.

## Mechanisms actually found

Links are pinned; these are source observations, not comparative benchmarks.

| Mechanism | Evidence | Transfer boundary |
| --- | --- | --- |
| Own list and item model | [`CreateListView`](https://github.com/derceg/explorerplusplus/blob/de422a0251e5736f65edac8d8b31e2f35ad60120/Explorer%2B%2B/Explorer%2B%2B/ShellBrowser/ShellBrowserImpl.cpp#L166), [`ItemInfo_t`](https://github.com/derceg/explorerplusplus/blob/de422a0251e5736f65edac8d8b31e2f35ad60120/Explorer%2B%2B/Explorer%2B%2B/ShellBrowser/ShellBrowserImpl.h#L174) | FileSpacer delegates these responsibilities to Windows. |
| Add/subtract sizes on selection transitions | [`OnListViewItemChanged` / `UpdateFileSelectionInfo`](https://github.com/derceg/explorerplusplus/blob/de422a0251e5736f65edac8d8b31e2f35ad60120/Explorer%2B%2B/Explorer%2B%2B/ShellBrowser/ListView.cpp#L853) | Requires reliable item identity and old/new state. |
| Correct totals and invalidate changed-item presentation | [`UpdateItem`](https://github.com/derceg/explorerplusplus/blob/de422a0251e5736f65edac8d8b31e2f35ad60120/Explorer%2B%2B/Explorer%2B%2B/ShellBrowser/DirectoryModificationHandler.cpp#L246) | Freshness is part of the design, not just addition/subtraction. |
| Retain find-data and reuse it for sorting/details | [`GetItemInformation`](https://github.com/derceg/explorerplusplus/blob/de422a0251e5736f65edac8d8b31e2f35ad60120/Explorer%2B%2B/Explorer%2B%2B/ShellBrowser/BrowsingHandler.cpp#L286), [`SortBySize` / `SortByDate`](https://github.com/derceg/explorerplusplus/blob/de422a0251e5736f65edac8d8b31e2f35ad60120/Explorer%2B%2B/Explorer%2B%2B/ShellBrowser/SortHelper.cpp#L49) | FileSpacer already retains eligible mixed-sort values. |
| Retrieve column data on display requests | [`OnListViewGetDisplayInfo`](https://github.com/derceg/explorerplusplus/blob/de422a0251e5736f65edac8d8b31e2f35ad60120/Explorer%2B%2B/Explorer%2B%2B/ShellBrowser/ListView.cpp#L595), [`QueueColumnTask`](https://github.com/derceg/explorerplusplus/blob/de422a0251e5736f65edac8d8b31e2f35ad60120/Explorer%2B%2B/Explorer%2B%2B/ShellBrowser/ColumnManager.cpp#L21) | Our native view owns its display scheduling. |
| Bounded icon-index cache followed by native retrieval | [`CachedIcons`](https://github.com/derceg/explorerplusplus/blob/de422a0251e5736f65edac8d8b31e2f35ad60120/Explorer%2B%2B/Helper/CachedIcons.cpp#L12), [`IconFetcherImpl`](https://github.com/derceg/explorerplusplus/blob/de422a0251e5736f65edac8d8b31e2f35ad60120/Explorer%2B%2B/Explorer%2B%2B/IconFetcherImpl.cpp#L33) | Initial visual reuse does not prove that extraction CPU is avoided. |

## Can our callbacks support incremental totals?

Yes, through an adapter, with two materially different designs.

### A. Public selection snapshots: compatible candidate E1

[OnStateChange](../../../src/FolderWindow.cpp) currently receives the view and a
reason such as `CDBOSC_SELCHANGE`. It increments the selection generation and
schedules work. It does not receive the changed item's identity or old/new
selection state. The automation SelectionChanged event has no parameters either.
Adding fields to our internal callback cannot manufacture those missing data.

An adapter can instead enumerate the current selection, match it against the
previous owned snapshot, derive additions/removals and produce an internal
delta. Retained values allow removal to subtract its old size and additions to
query only missing sizes. Keep an exact-count consistency check and the original
full calculation for unsupported, invalidated or incomplete results.

For `k` currently selected items and a small change, the remaining work is still
approximately a traversal of `k` identifiers plus matching. Property retrieval
can approach the number of additions and invalidated entries instead of `k`.
This is not Explorer++'s direct per-item constant-work notification path.
The best hypothesis is a large selection with small repeated changes, not every
selection workload. After a reset to one item, selecting everything again has
little overlap if only the previous selected set is retained. Keeping values for
deselected items is a separate lifetime/memory decision, not a free benefit.

Correctness prerequisites:

- Own identifiers and property values; tie them to the live view/folder and
  selection/content generations. Display index, item count, path or pointer
  equality alone does not establish reusable identity and fresh size.
- Invalidate on relevant rename, deletion/replacement, size/attribute update,
  refresh, folder/view replacement and validation. A file can change size while
  remaining selected. A selection-generation match alone is insufficient.
- The current ordinary-folder window notifications protect the folder's own
  identity/deletion and ancestors; they are not a complete child-size feed.
  Any additional content notification/invalidation design and its overhead must
  be qualified. The mixed provider's existing invalidation is not automatically
  available to every ordinary view.
- Preserve typed `PKEY_Size` semantics, unknown values, zero-byte files, errors
  and the distinction between no known size and a known total of zero. On doubt,
  recompute; never publish an approximate or partial total as exact.
- Bound retained memory, handle allocation failure, reentrancy, close and late
  results, and avoid maintaining expensive totals when the status is not shown.

This adapts the calculation around the existing Shell view. It requires no new
child-control discovery or interception.

### B. Observe native control deltas: exploratory, outside current scope

`LVN_ITEMCHANGED` carries item and state information in a list control; owner-data
range changes can instead use `LVN_ODSTATECHANGED`. Observing such notifications
could potentially approach direct delta processing while keeping the Shell view.
However, it would extend FileSpacer's currently bounded child-control access.
The control's item index is not our stable folder identity, and its opaque
`lParam` cannot be interpreted as Explorer++'s owned item index.

This needs a separate compatibility prototype: recognized sender, correct mapping
to owned Shell identity, range/all-items changes, sorting/grouping, insertion and
deletion, mode recreation, duplicate/coalesced/missing notifications and reentrant
callbacks. Unknown/inconsistent cases must rebuild from the public selection.
Queuing an index and resolving it after a reorder is unsafe. Do not copy a private
notification number or replace the Shell view callback to obtain undocumented
payloads. No equivalent reliable delta feed was established through our current
public callbacks; this is not a proof that no alternative API could ever exist.

The source audit authorizes no expansion of these control-access boundaries.
Design A is the compatible candidate to measure first.

## Other candidates and ranking

All benefits are unmeasured hypotheses; a shorter helper path is not a measured
application gain. E1/E2 can overlap and must not be added as independent savings.

| Candidate | Plausible CPU benefit | Cost / confidence | Recommendation |
| --- | --- | --- | --- |
| E1: snapshot-derived selection totals with valid retained sizes | Conditional medium potential for large, mostly unchanged selections; none established for complete selection/reset cycles. | Medium-high: identity, freshness and matching may outweigh avoided reads. | Attribute selection enumeration versus property CPU, then qualify a small public adapter. |
| E2: reuse eligible mixed-provider values across comparison and typed metadata readers | Conditional low-medium, confined to requests actually passing through that provider with reusable values. | Medium: cache association, representations, invalidation and lookup contention. | Count cross-reader reuse before changing code. |
| E3: reuse an already validated selection count within one update chain | Very small: at most a redundant count query in that path. | Low, but generation/reentrancy checks still matter. | Reserve, not a standalone acceleration workstream. |
| Native control delta observer, design B | Potentially less enumeration, no demonstrated compatibility or gain. | High; extends the approved integration boundary. | Separate design/prototype decision, not a drop-in implementation. |

### E2: share data where we own the provider boundary

[MixedFolderProvider.cpp](../../../src/MixedFolderProvider.cpp) already caches
eligible Name/Date/Size values for comparisons, with bounded storage, owned data,
per-view ownership and cross-apartment sharing. Its `GetDetailsEx` and
`GetDetailsOf` currently delegate to the native folder. Reusing an eligible value
for a typed read is a possible transfer of the retained-item-data principle.

First establish that the real callers reach this provider and request the same
property/identity within a valid generation. The existing lookup uses pointer
hints checked against owned PIDL bytes; cloned IDs from another reader need not
hit. Do not equate value equality in a stable helper with real cross-reader hits.
Ordinary native views do not gain from a provider they do not use.

The [mixed-sort investigation](../mixed-sort-cpu/results-2026-11-29.md) previously
rejected eager cache association: metadata-only objects paid for lookup without
benefit. It also rejected a view-only cache which the real sorting apartments
could not reach. Any extension must overcome those actual failure mechanisms,
not repeat the rejected design under another name.

Preserve exact native `VARIANT` types, HRESULTs, allocation ownership and fallback.
Do not silently expose the comparator's `PROPVARIANT` conversion as an equivalent
public property result. `GetDetailsOf` returns presentation data, including
provider/locale-dependent formatting, and is not interchangeable with a typed
value. Existing enumeration/rename/native-change invalidation is a starting point;
extending public metadata caching must also respect `SFGAO_VALIDATE`, which can
invalidate native filesystem property caches. Native code already caches some
properties, so duplicate application caching may cost more than it saves.

### E3: one count, one valid update

`updateSelection` obtains `SVGIO_SELECTION` count before calling `updateStatus`,
which obtains it again. A scoped reuse is conceivable if view and selection
generations are still valid after all intervening native calls. Other status
entry points must retain fresh queries. This is a local audit finding, not a
direct Explorer++ technique and not a reason to maintain a global count cache.

## Techniques not promoted as new CPU improvements

- The Name/Date/Size comparison cache and the direct typed-property path for large
  selection totals are already implemented and measured in FileSpacer. Do not
  count their historical gains again as Explorer++ improvements.
- Own-list column/thumbnail demand scheduling, direct row invalidation and
  application-controlled insertion/filtering would duplicate or replace work
  owned by our Shell view. Adding a second enumerator/watcher does not itself
  reduce native work.
- The icon cache supplies an initial index, but display requests still start
  native retrieval. It is not evidence that a global icon cache would reduce
  FileSpacer CPU. Menus are a separate owned surface requiring their own reuse
  counts and freshness policy; their asynchronous loading is already present.
- Moving jobs to threads improves waiting behavior only when work is contained;
  it does not by itself reduce CPU. No thread-pool, coroutine dependency, new
  thumbnail renderer or C++ language migration follows from this audit.
- Do not repeat rejected find-data/filter caching or enumeration batching merely
  because another manager retains PIDLs. Keep exact native sorting, filtering,
  selection/focus, icon placement and fallback behavior.
- Notification inspection batching remains Tablacus candidate T2, not a second
  independent Explorer++ gain. The two audits form one candidate list.

## Qualification and next action

For E1, measure real FileSpacer calling-thread and whole-process user+kernel CPU
for selection enumeration, typed size reads and update publication separately.
Use the existing comparison transport and isolated fixtures. A small temporary
probe should compare a large selection with single-item toggles, growing/shrinking
ranges, complete selection/reset and changed sizes without changing selection.
Record exact identities, count, byte total and unknown-size behavior. Include
rename/replacement, filter/sort/mode changes, owner closure and unsupported
provider fallback. Hashing, PIDL copying, invalidation and memory overhead belong
in the candidate cost. Never infer CPU savings solely from fewer property calls.

For E2, first record caller/thread, property, identity reuse, native retrieval CPU,
cache hits/misses and invalidations during real mixed Details rendering, sorting
and status work. Only build a candidate if this exposes a material avoidable cost.
Reuse affected native state/selection, `30-tri-melange` and status-total cases;
temporary attribution belongs outside default regression discovery.

Keep distinct Release EXE/DLL pairs, balanced ABBA comparisons, exact outputs and
normal exit including deferred work. `GetProcessTimes` across FileSpacer threads
is primary; `GetThreadTimes` scopes and cycles provide attribution. Driver CPU,
other processes, waiting and elapsed time are not application CPU. Use whole
workloads after warm-up; reject a candidate whose complete-workload result is
negligible, regresses or depends on weakened behavior. No numerical gain or new
cumulative changelog total is justified by this audit.

Recommended next step: one bounded attribution of E1, including its matching/
invalidation cost, and E2's real reuse potential. The smaller Tablacus T1 remains
the lower-risk implementation candidate if these costs leave little headroom.
The current evidence does not justify another broad architecture change or an
automatic sequence of additional software audits.

No C++ source or test was modified. No build, UI/CPU test, clang-tidy or Cppcheck
was run for this documentation-only delivery; previous analysis verdicts remain
unchanged. This is a feasibility/ranking result, not a runtime validation.

## Public contracts checked

Local Windows SDK 10.0.19041.0 declarations in `ShObjIdl_core.h`, `ShlObj_core.h`
and `CommCtrl.h` were checked alongside official documentation:

- [ICommDlgBrowser::OnStateChange](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-icommdlgbrowser-onstatechange) and [SelectionChanged](https://learn.microsoft.com/en-us/windows/win32/shell/shellfolderview-selectionchanged): current notifications do not supply item deltas.
- [LVN_ITEMCHANGED](https://learn.microsoft.com/en-us/windows/win32/controls/lvn-itemchanged) and [LVN_ODSTATECHANGED](https://learn.microsoft.com/en-us/windows/win32/controls/lvn-odstatechanged): control notifications have different payloads and range behavior.
- [GetDetailsEx](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-ishellfolder2-getdetailsex), [GetDetailsOf](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-ishellfolder2-getdetailsof) and [SFGAO_VALIDATE](https://learn.microsoft.com/en-us/windows/win32/shell/sfgao): typed metadata, presentation and native-cache validation are distinct contracts.
