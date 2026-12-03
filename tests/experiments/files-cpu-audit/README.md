# Files CPU audit and menu attribution, 3 December 2026

## Decision

No new product optimization is retained. Files offers useful examples of sharing
prepared images, deduplicating in-flight loads and retaining startup catalogs.
Most of its file-list savings require an application-owned list and item model,
whereas FileSpacer delegates these responsibilities to the native Shell view.

The closest small compatible candidate is reuse of fixed title-menu glyphs. It
was measured before adding a cache: all synchronous menu preparation together
uses approximately 47 or 63 ms of application thread CPU across 32 openings,
depending on composition. Glyph rendering is only part of that work. Roughly
1.5–2 ms CPU per opening for the entire preparation does not justify a new cache
and its theme/font/lifetime rules as the next acceleration workstream. These
are CPU observations, not menu latency or a measured optimized/reference gain.

Do not announce faster folder rendering or another cumulative changelog gain
from this audit. No application source, permanent regression or changelog changes.

FileSpacer baseline: `main`, `61efb4296a9aa547955a08b1af4ed7e400e22949`.
Audit branch/worktree: `codex/files-cpu-audit`, `worktrees/files-cpu-audit`.
Other worktrees and the main checkout are unchanged.

Files revision inspected:
[`a1d6218f397b522c447ed34cb69ac72233cdf87b`](https://github.com/files-community/Files/commit/a1d6218f397b522c447ed34cb69ac72233cdf87b).
Review covered icon services/caches, shared load tasks, Shell image retrieval,
folder enumeration, thumbnail loading, context-menu construction/sessions,
startup/location catalogs and shared settings. Files was neither built nor run;
its mechanisms are source observations, not a comparative benchmark. No source
dump, third-party code or additional runtime dependency is delivered.

## Mechanisms found and their transfer limits

| Mechanism / pinned source | Actual work avoided or deferred | FileSpacer boundary |
| --- | --- | --- |
| [App icon cache](https://github.com/files-community/Files/blob/a1d6218f397b522c447ed34cb69ac72233cdf87b/src/Files.App/Services/Storage/IconCacheService.cs#L18) retains both icon bytes and dispatcher-affine `BitmapImage` values, keyed by type, requested size and DPI. | Reuses retrieval results and decoded display images. | Applicable in principle to owned menu images. Not permission to substitute a generic extension icon for a custom folder/file icon or to change the Shell list renderer. |
| [Server generic cache](https://github.com/files-community/Files/blob/a1d6218f397b522c447ed34cb69ac72233cdf87b/src/Files.App.Server/Caching/IconCache.cs#L12) and [CachedTask](https://github.com/files-community/Files/blob/a1d6218f397b522c447ed34cb69ac72233cdf87b/src/Files.App.Server/Caching/CachedTask.cs#L7) share pending/completed loads. | Avoids equivalent concurrent loads; completion, expiry, failure and invalidation are explicit. | Requires repeated equivalent requests with useful overlap. FileSpacer already bounds optional workers and cancels superseded menu requests. No material duplicate-load CPU cost was established here. |
| [Thumbnail loading](https://github.com/files-community/Files/blob/a1d6218f397b522c447ed34cb69ac72233cdf87b/src/Files.App/ViewModels/ShellViewModel.cs#L1477) skips some per-item retrieval when the preloaded generic image is considered final. | Some real request elimination, distinct from merely trying cached thumbnails first and generating later. | Depends on Files' owned items and icon classification. FileSpacer does not schedule thumbnail work inside the native list. Copying that policy into a second enumerator would duplicate work and risk icon semantics. |
| [Win32 enumeration](https://github.com/files-community/Files/blob/a1d6218f397b522c447ed34cb69ac72233cdf87b/src/Files.App/Utils/Storage/Enumerators/Win32StorageEnumerator.cs#L23) builds owned items from find-data and publishes batches. | Reuses enumeration data and controls list publication. | FileSpacer does not own native insertion or display scheduling. Earlier rejected find-data/filter and metadata-cache experiments are not new candidates under another name. |
| [Initialization catalogs](https://github.com/files-community/Files/blob/a1d6218f397b522c447ed34cb69ac72233cdf87b/src/Files.App.Server/Catalogs/InitializationCache.cs#L13), [location catalogs](https://github.com/files-community/Files/blob/a1d6218f397b522c447ed34cb69ac72233cdf87b/src/Files.App.Server/Catalogs/LocationCatalog.cs#L11) and [watchers](https://github.com/files-community/Files/blob/a1d6218f397b522c447ed34cb69ac72233cdf87b/src/Files.App.Server/Catalogs/CatalogWatchers.cs#L11). | Retains repeated namespace enumerations with expiry and invalidation; shares startup requests. | Potentially relevant to Quick Access/parents, but a fresh popup snapshot currently preserves external pin/rename changes. A persistent cache needs a reliable freshness design and a demonstrated avoidable CPU cost. No broad catalog/watcher subsystem is justified by this audit. |
| [Menu view-model builder](https://github.com/files-community/Files/blob/a1d6218f397b522c447ed34cb69ac72233cdf87b/src/Files.App/Data/Models/ContextMenuFlyoutItemViewModelBuilder.cs#L47) returns early for explicitly hidden actions. | Avoids building unavailable presentation, sometimes before querying command state. | FileSpacer already renders glyphs only for included entries, though some path/attribute/parent/history preparation still precedes composition filtering. Parent-query cost in the probe below is small. This is not a reason for a new cache or command-system rewrite. |
| [Persistent STA pool](https://github.com/files-community/Files/blob/a1d6218f397b522c447ed34cb69ac72233cdf87b/src/Files.Storage/Windows/Managers/STATask.cs#L17). | Can avoid repeated thread/apartment creation; scheduling alone does not remove extraction CPU. | Files uses twelve persistent workers and an unbounded queue in this path. Do not copy that policy over FileSpacer's bounded admission behind stalled providers without measured CPU headroom. |

Out-of-process service calls, asynchronous menu details and cancellation mainly
contain waiting or isolate failures. They are not established CPU accelerations;
serialization and image encoding/decoding also have costs. Preserve the earlier
responsiveness work rather than counting it again as rendering acceleration.

## Matching FileSpacer code

`ItemWindow::captionWindowBitmap` already obtains and copies the live window
icon instead of re-extracting each folder's Shell image. Its bitmaps belong to
one popup. `ShellMenuIcons` loads item-specific images asynchronously with bounded
admission; native customized icons remain distinct from stock fallbacks.

`captionCommandBitmap` creates a GDI+ image/font, draws a fixed glyph and copies
premultiplied pixels to a menu-owned DIB on each request. Sharing its prepared
pixels could avoid repeated drawing without sharing mutable menu ownership.
That is the compatible candidate measured below, not an implemented cache.

The settings comparison also fails to establish a broad new hot path. Files'
settings services share context and publish change events
([base settings](https://github.com/files-community/Files/blob/a1d6218f397b522c447ed34cb69ac72233cdf87b/src/Files.App/Utils/Serialization/BaseJsonSettings.cs#L53)).
FileSpacer's opening animation already retains configured duration. The label
adaptation is enabled when settings/view bindings change; it does not reread
preferences per painted item. The shortcut getter in `FolderWindowInput.cpp`
is behind the button-down/double-click filter, not every mouse-move or message.
Some title-layout/badge queries still read settings, but no material attributable
CPU cost supports replacing live registry reads with a general process cache.
Cross-process/test isolation and preference freshness remain requirements.

## Bounded title-menu attribution

One Release executable, real FileSpacer in AgentWin11 (Windows 11), with the
existing isolated regression transport. Two cases each open one folder with
32 files and display/cancel the real title popup 32 times using actual guest
pointer input and Escape. One uses the default composition, the other all valid
custom actions. Nilesoft is disabled in the isolated test environment. There is
no host input, synthetic menu-only substitute or optimized variant.

Each popup must contain the expected commands, apply the chosen composition
and preserve its exact command-ID sequence across openings. Final selected
identity `f-000.txt`, focus, file count and normal zero-exit closure are checked.
Only one test folder window is open, so the existing-window icon conversion
scope is not exercised; this is not coverage of every menu/provider situation.

Temporary scopes in `ItemWindow.cpp` measure calling-thread user plus kernel CPU
and thread cycles for preparation up to `TrackPopupMenuEx`, glyph rendering,
window-icon conversion and parent identity lookup. The existing process helper
measures all FileSpacer threads. Menu-phase counters span the 32 open/cancel
actions; whole-lifetime counters additionally include startup and normal closure.
Driver CPU is excluded, elapsed waits are not CPU, and application work performed
during those waits remains included. Nested scopes must not be added as disjoint
costs. Short thread scopes have coarse CPU accounting; cycles are complementary
observations and are not converted into milliseconds.

| Observation | Default composition | Custom composition |
| --- | ---: | ---: |
| Popup preparations | 32 | 32 |
| Fixed glyph draws | 128 | 160 |
| Preparation thread CPU ms, aggregate | 46.875 | 62.500 |
| Preparation thread cycles | 202,849,878 | 264,864,006 |
| Glyph thread CPU ms, aggregate | 0 counter ticks | 31.250 |
| Glyph thread cycles | 112,310,923 | 135,547,958 |
| Parent-identity lookup cycles, 32 calls | 41,447,739 | 45,843,329 |
| All-thread menu-phase CPU ms | 265.625 | 390.625 |
| All-thread menu-phase cycles | 962,727,080 | 1,649,058,096 |
| All-thread whole-lifetime CPU ms | 812.500 | 828.125 |
| All-thread whole-lifetime cycles | 2,986,667,885 | 3,608,564,820 |

Zero glyph CPU ticks in the default case do not mean zero rendering work.
Drawing is about half of preparation cycles, but preparation is already small
in absolute CPU per user action. A hypothetical cache would retain misses,
lookups, DIB allocation/copying and invalidation costs. The table is one sample
per composition with probe overhead, not a predicted saving, universal upper
bound, latency measurement or performance acceptance comparison. No general
rendering claim follows from a high ratio within this small helper.

Both cases PASS in run `4c1eb6fa35b74946a2df3ff7802c73a1`: runner exit zero,
isolated state restored, production state unchanged, no cleanup errors. All
counter failure counts are zero. Instrumented MSVC/NMAKE x64 Release build
completed without a new `/W4` warning. Probe EXE SHA-256:
`B3FA45D245A34D8FB65D1DA60F685874F9CB04079BD32390C4D99E2D5D4772E2`.

No cache prototype, optimized/reference ABBA, Windows 10 run or full regression
suite was warranted by this preliminary attribution. `ItemWindow.cpp` is restored
byte-for-byte to baseline. Temporary stages, probes, binaries and raw packages
are retired after extracting this report. Only this useful summary is retained.
There is no delivered C++ change, so no additional Debug build or clang-tidy/
Cppcheck run is claimed or required for this documentation-only result; previous
static verdicts remain unchanged. No installer, merge, push or release.

## Previous workstream closure

The native selection-delta prototype is abandoned by the user's decision.
Its worktree `worktrees/native-selection-deltas` was removed after checking
tracked/untracked/ignored files and use of its exact EXE/DLL targets. Only
regenerable Debug/Release builds were removed (about 210 MB). Its implementation
and complete qualification/abandonment report remain on branch
`codex/native-selection-deltas`, tip `1f7575f9`. No feature or prototype-specific
test is merged into main. To retrieve that report without recreating a worktree:

```bash
git show codex/native-selection-deltas:tests/experiments/native-selection-cpu/README.md
```

The compatible candidates from the Explorer++ and Tablacus audits have already
been qualified or rejected on their respective branches. This audit supplies no
new broadly useful CPU candidate to promote ahead of them. Further work should
start from a material complete-workload CPU cost with enough application-owned
work to remove, rather than automatically adding another cache or another
software audit. Existing native view-mode/spacing costs remain distinct from
these small owned-menu costs.

## Documentation integration and changelog check, 3 December 2026

At the user's request, main fast-forwarded to audit commit `d3f0aec8`. Only this
report is integrated; the earlier statements about no merge describe the audit
delivery before that request. No abandoned prototype is merged.

The existing 1.6.2 performance entry remains unchanged: around 10% less CPU in
Icon view and 8% in Details. The four observations per arm in each of the four
retained workload summaries reproduce their recorded medians. Summing those
medians by view gives 5,585.9375 → 4,953.125 ms (11.3287%) for Icons and
16,382.8125 → 15,093.75 ms (7.8684%) for Details, consistent with the end-user
rounding and the previously documented variation. This is a check of existing
measurements, not a new benchmark of the current application. Neither this
audit nor a rejected prototype contributes an additional saving or changelog
entry. No build, UI test or static analysis is rerun for this documentation-only
integration.
