# Workstream closure review, 3 December 2026

## Result

Reviewed all eleven registered development worktrees, current Git history and
the available FileSpacer task histories. Two delegated reviews checked the
shutdown changes and historical unfinished work. No other active task was
found to require concurrent writes to the main checkout.

Two completed developments were genuinely missing from main. Merge `fa2bb519`
integrates both, without a new implementation during this review:

- [Automatic update cancellation](../update-cancellation/README.md): stopping
  automatic checks can cancel pending WinINet work instead of retaining the
  process until a synchronous network operation returns.
- [Cancellable Jump List shutdown](../jumplist-shutdown/README.md): closing the
  last window interrupts our contended mutex wait and joins the actual COM STA
  worker safely, including callbacks marshaled to the main STA.

Already admitted Shell/provider operations still complete normally. Neither
change promises an arbitrary filesystem/COM deadline. Manual update checks and
installer downloads are outside this cancellation qualification.

The six abandoned CPU investigations now have concise reports on main:
[incremental totals](../incremental-selection-cpu/README.md),
[mixed metadata](../mixed-metadata-cpu/README.md),
[notification inspection](../notification-inspection-cpu/README.md),
[partial options](../partial-options-cpu/README.md),
[Shell bounds](../shell-layout-cpu/README.md) and
[native selection deltas](../native-selection-cpu/README.md).
Their rejected prototype code is not integrated.

## Registered worktrees

Paths below are relative to `worktrees/`. Following explicit cleanup approval,
all ten completed/abandoned worktrees were removed. Their branches are retained
at the inspected tips. Only `shell-default-opening` remains registered alongside
the main checkout.

| Worktree | Tip inspected | Outcome |
| --- | --- | --- |
| `explorer-icon-grid` | `27b075ad` | Already integrated; development complete. |
| `files-cpu-audit` | `d3f0aec8` | Already integrated; no worthwhile additional CPU optimization retained. |
| `incremental-selection-totals` | `78b517f7` | Abandoned prototype; summary preserved on main. |
| `jumplist-shutdown` | `267e1955` | Qualified shutdown change now integrated by `fa2bb519`. |
| `mixed-metadata-reuse` | `01d6d2e0` | Abandoned prototype; summary preserved on main. |
| `navigation-responsiveness` | `e03b880c` | Already integrated; development complete. |
| `notification-inspection-cpu` | `d5fdcee4` | Abandoned prototype; summary preserved on main. |
| `partial-options-performance` | `20a9f250` | Abandoned prototype; summary preserved on main. |
| `shell-default-opening` | `cc0c1758` | Integration complete; retain the unresolved 20H2 diagnostic kit described below. |
| `shell-layout-cpu` | `41d0970d` | Abandoned prototype; summary preserved on main. |
| `update-cancellation` | `cdd7e81e` | Qualified shutdown change now integrated by `fa2bb519`. |

All eleven had clean tracked/untracked development state at inspection.
Ignored builds, VM packages and investigation files were inspected separately.
The ten completed/abandoned worktrees other than `shell-default-opening` were
retired with `git worktree remove`. A remaining navigation directory caused by
Windows path-length limits was removed after Git deregistration. All ten
directories are verified absent and all eleven branch tips remain unchanged.
Useful qualification results are retained in Git rather than a new binary
evidence archive. Generated builds, raw logs and temporary investigation inputs
were discarded. The grid worktree's junction to the main website dependencies
was detached without deleting its shared target. The 20H2 worktree, diagnostic
script and test package remain intact.

Old branches with rewritten ancestry are not automatically unfinished code.
Equivalent patch checks confirmed representative installer, site navigation,
Windows 11 Pro capture, title-menu, gesture and mixed-sort changes already in
main. Old branches were not merged wholesale or rewritten.

## Finishing completed during this review

Nine translated changelogs were missing versions 1.6.1 and 1.6.2. They now match
the English release entries. Only each translation's `CHANGELOG.md` reference
in `source-state.json` was refreshed; unrelated translation baselines remain
unchanged. An initial documentation run exposed these stale references
(21/26 passed); after correcting them, all 26 checks passed.

The existing responsiveness entry now reads:

> Improved responsiveness, especially when locations respond slowly, and reduced shutdown delays from background tasks.

There is still one CPU-performance entry, with the existing measured cumulative
estimates: around 10% in Icon view and 8% in Details view for large folders.
This closure work introduces no new CPU measurement or performance percentage.

## Verification executed on the integrated code

The integrated product sources, regression sources and transport were checked
against `codex/jumplist-shutdown` and are identical. Its update-cancellation
ancestor is included. This permits reuse of the detailed Windows 10/11
qualifications in the two linked reports: fourteen final case executions total,
including real application/native Shell probes. Those fourteen were not rerun
as a new full suite during this closure review.

New checks from main:

| Check | Result |
| --- | --- |
| MSVC/NMAKE Debug x64 build | PASS; no new `/W4` warning. |
| Windows 11 `04-shell-sta/02-JumpListWorker.ps1` | 1/1 PASS; run `7a2e5585663348afabc2b7dcdd00e945`. |
| Windows 11 `10-manifeste-maj/02-AnnulationReseau.ps1` | 1/1 PASS; run `ef017115126b4fd99b0508c70023f031`. |
| `node --test website/releases.test.mjs website/generate.test.mjs` | 26/26 PASS, none skipped. |

Both new VM runs report `RunnerExitCode=0`, `StateRestored=true`,
`ProductionUnchanged=true` and no cleanup errors. These native helper tests
exercise production code with controlled external boundaries; they are not a
new real-application UI campaign. No host mouse/keyboard test was run.
No new Release build, installer, release or publication was performed.

Integrated Debug executable SHA-256:
`0A88F8E0C0922DB3753C522D700A3F0C21027F56600BA146A6F0F2600B9C8BF5`.

### Fresh static analysis: REVIEW

clang-tidy 23.1.4 and Cppcheck 2.22.0 each completed six candidate units and four
baseline product units at `16cababe`: twenty usable analysis runs, all exit zero,
maximum 7.81 seconds per unit. Six additional Cppcheck configuration checks
completed. Configuration was Windows x64/C++14/Debug, real SDK 10.0.19041.0 and
MSVC/ATL 14.44.35207 for clang; official Windows, ATL and SQLite models plus
project headers for Cppcheck.

Candidate coverage: `ClosedWindows.cpp`, `Update.cpp`, `main.cpp`,
`UpdateInstaller.cpp`, `JumpListWorkerTests.cpp` and
`UpdateCancellationTests.cpp`. Both modified headers and the extracted
production worker functions are covered. No timeout, crash, missing clang
dependency, unusable local parsing or reduced ATL coverage remains.

No new confirmed defect remains. REVIEW retains the examined advisories:
WinINet's fixed callback signature/context cast, a buffer used exclusively as
API output, fully initialized test aggregates, and fixture style, ownership and
exception warnings. The two `updateThread` use-after-release reports are also
present in the actual baseline. The linked development reports explain the
individual findings. No checks were suppressed and no C++ source was changed
merely to silence these diagnostics.

## Remaining diagnostics and boundaries

| Item | Established state | What would resolve it |
| --- | --- | --- |
| Cold network/mapped-drive shortcut on Windows 10 20H2, build 19042.685 | User-observed failure when FileSpacer is not already running; not reproduced on current 19045/26100 VMs. The existing diagnostic kit remains in `shell-default-opening`. | Run that kit on the affected machine and inspect the actual COM/Shell registration and launch result. Current VM passes do not establish its cause. |
| Alt plus two-finger touchpad tap | Physical right-button handling already uses the normal Windows messages. Touchpad/keyboard suppression is a hypothesis, not a diagnosis. | Trace the delivered button/Alt events on the affected hardware. Injected VM mouse input does not reproduce that gesture. |
| Historical Snap marker return, `28-apercu-affichage/05-Grille` | One Windows 11 timeout on 20 November; three isolated reruns and an 80/80 diagnostic campaign passed. No cause established. | Preserve as an unresolved intermittent observation; collect targeted state if it recurs. The later clipped-press/ReBar diagnosis concerns a different failure. |

Several apparent unfinished requests are superseded: right-button background
resize without Alt was implemented later, native non-Icon ListView origin
compensation covers the old small-icon placement problem, and SQLite
initialization/recovery has newer qualified fixes. The old SQLite prototype is
not a pending merge. Documentation/media and Documents-icon tasks are complete.

Broader SQLite ready-connection contention, multiwindow saves, genuinely stalled
disk I/O, arbitrary admitted Shell calls, separate DNS/proxy/connect stalls and
manual-update/installer cancellation remain qualification or future exploration
boundaries. They are not represented as diagnosed defects or unfinished parts
of the two delivered shutdown fixes. Previously deferred broad responsiveness
explorations are not silently restarted by this closure review.
