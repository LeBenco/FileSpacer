# 1.7.0 qualification and regression usefulness review

Qualification started on 3 December 2026. Main was reconciled with GitHub in
`dabd8dad`; `321ffcc7` completed the version preparation. The two resource
definitions are now 1.7.0, shared by the EXE, provider DLL, About page, update
comparison, HTTP user agent and storage diagnostics. No other application
implementation change was required for this release preparation.

The root changelog and nine translations use the 1.7.0 heading and anchor.
They retain the two approved performance/responsiveness entries, including the
single cumulative CPU estimate: around 10% in Icon view and 8% in Details view.
Regression cleanup has no additional end-user changelog entry.

## Catalogue decision

The review covered the 123 application cases, two development-tool cases and
fourteen explicitly selected stress cases, following delegated wrappers to their
native or shared scenarios. It examined the risk protected, meaningful assertions,
realistic product entry paths, repeated combinations and previous execution cost.
It is a maintenance judgment, not a numerical prediction of every future defect.

The resulting catalogue contains **122 application cases (36 Internal, 86 UI),
two Tools cases and thirteen stress cases**. Six harness-integrity cases remain
in the application qualification: they protect against false PASS results,
unreported crashes, stale native artifacts and accidental stress discovery.

| Area | Retained coverage and removed excess |
| --- | --- |
| Configured gestures, `24/02` | Four real remapped gestures replace the 64-case Cartesian product. They cover move/resize, left/middle/right buttons, Ctrl/Alt/Shift, background/item roles, two owners, selection, Apply/Cancel and disabling. Default Alt-left move and Alt-right resize retain their dedicated cases. The cosmetic collapsed-editor assertion is removed. |
| Window closure, `07/03`, `07/04` | One early closure replaces four identical launches. Refresh, filter, empty filter and filter clearing each retain one queued-command closure, instead of two. Normal process exit remains mandatory. |
| Spatial identity, `01/02` | Two concurrent launch requests replace twelve. Alias/shortcut deduplication, separate identities, renaming and saved geometry remain checked. |
| Storage, `01/01` | Two writer processes, each inserting then updating its row, replace eight processes performing one hundred writes each. Exact committed state and icon bytes remain checked. Dedicated mutex/recovery cases still establish controlled contention separately. |
| Scroll restoration, `07/08` | Six representatives retain medium icons, small icons, List, Details, Tiles and free icons. Two additional Icon-size presets are removed; the same capture/restore branch serves them. Ordinary reopen, independent selection and no stale replay after refresh remain checked. History-based reopening remains a separate `07/05` contract. |
| Extracted geometry and view adapters, `01/03`, `01/04` | Two requested-mask examples replace enumeration of all 32 masks. Column format and property-ID examples replace mutation of every key byte. Geometry capture failures, normal/minimized/maximized placement, DPI, grouping and unsupported-getter preservation remain checked. |
| Native stored icon state, `18/02` | Artificial placed coordinates of 100 million and near 1.7 billion pixels are removed. A normal negative position and the actual legacy unplaced sentinel, including DPI changes, remain checked. |
| Placement, `26/01` | Empty work areas and zero-width inputs are removed: `findWindowPlacement` rejects these before calling the placement algorithm. Real bounds, clipping, oversized windows, occupied/free space and order independence remain checked. |
| Local help, `30/01` | Realistic `fr-CA` and unsupported `ja-JP` routing replace invented `*-XX` regions and repetitive language examples. Unicode/special-character paths, missing translation, language-query failure and launch error remain checked. Static menu ordering/count and F1 resource rechecks are removed. |
| Regional resources, former `31/01` | The standalone Windows resource-loader matrix is retired. It reconstructed the language list in its own executable instead of exercising product startup. This intentionally retires automatic binary-resource fallback checks for those regional variants. Mnemonic/resource-content checks remain. |
| Manifest stress | The fixed-seed 50,000-random-buffer scenario is retired. A diagnostic using its exact generation loop found **zero `FSUP\n` prefixes**; it never reaches manifest-field validation. Existing valid-seed mutations still check version, trusted URLs, hash, size, malformed/truncated responses and output preservation. |

These are explicit coverage reductions. Four gesture representatives are not
claimed equivalent to all 64 interactions; the decision drops low-value
cross-products while retaining important mechanisms and product boundaries.
Removed inputs remain in Git history, not in new duplicate stress scenarios.

Retained high-risk areas include SQLite recovery/data preservation, stale
notifications and identity, independent selection/focus, real Shell commands,
menu reentrancy, lifetime/cancellation, custom native rendering and the optional
private selection backend. Its module/CFG/cache/target checks protect calls into
changing Windows binaries; malformed or obsolete descriptors are credible inputs,
not grounds to delete these checks merely because the suite is expensive.

The thirteen remaining stress cases stay outside ordinary discovery. Large
folders, actual monitor/DPI transitions, endurance and held-input geometry are
explicit qualification tools; none was added to the release suite by this review.

## Executed qualification

The application implementation and build/transport are unchanged between the
pre-cleanup and final test revisions. Source, binary and prepared-artifact
identity were checked. Full campaigns already in flight kept their immutable
prepared packages; revised cases were then built and run separately through
the existing client preparation and VM transport, with no second test harness.

| Check | Result |
| --- | --- |
| MSVC/NMAKE application Debug and Release x64 | PASS; EXE and DLL report 1.7.0, no new product `/W4` warning. |
| Documentation/distribution Node checks | 88/88 PASS; the four cache checks passed again after their C++ stress-path example was updated. |
| Real tracked-link check | 147 documents / 725 links PASS, including this report. |
| Full Windows 11 Release, pre-cleanup | 123/123 PASS; `53e9dd78671a4e6384d9c59cd10929d5`. |
| Full Windows 10 Debug, pre-cleanup | 123/123 PASS; `405afb990fc54887890257b83e32dba3`. |
| Revised selection, Windows 11 Release | 11/11 PASS; `3fedae2b901649c0aae1f66ff98c8d4a`. |
| Revised selection, Windows 10 Debug | 11/11 PASS; `2a65a25fef8942bb94ffd2e7f5220de3`. |

Completed VM qualifications have `RunnerExitCode=0`, `StateRestored=true`,
`ProductionUnchanged=true` and no cleanup errors. The revised selection includes
all eleven modified surviving cases; it does not pretend that retired cases
were executed by the final catalogue. Native extracted/simulated helpers and
real application/Shell cases remain distinguished by their case definitions.

On the same Windows 11 Release VM, `24/02` took 208.18 seconds before cleanup
and 22.21 seconds afterwards. These are individual elapsed test observations,
not application CPU savings or a measured whole-suite speed-up.

Initial revised preparation `f964909177384b34b1b911cb1ddb36aa` failed before guest
execution because `<vector>` had been removed while the extracted documentation
implementation still used it. The include was restored; final compilation and
all eleven cases passed. The first website run failed on two existing trailing
directory-link forms; `b300f115` corrected their spelling, the real link check
passed, and website run `47202353613` completed successfully.

Host executable SHA-256 values:

- Debug: `12DF473BBC42792D5A6AAF3E569074C622C394A481E0C5BD13561301AC100114`.
- Release: `F1BDF98DA65B1C613DE2D54030D158FC0BC301D4CD7D7BEF9624D7CFDDB47EAD`.

## Static analysis

**PASS for the version and test changes in this preparation.** Historical
REVIEW verdicts for previously integrated developments are retained; this report
does not convert them into a global product PASS.

The resource version change was covered through `Update.cpp` in Debug and
Release, with clang-tidy and Cppcheck before and after the change. No new
diagnostic or coverage failure remained.

For cleanup, both tools completed baseline `b300f115` and candidate coverage of
six units in both configurations: **48 usable analyses plus twelve Cppcheck
configuration checks**, maximum 6.60 seconds per process, all exit zero. Units:
`StorageRegression.cpp`, `NativeShellStateTests.cpp`, `WindowPlacementTests.cpp`,
`DocumentationTests.cpp`, and generated `GeometryTests.cpp` / `ViewAdaptersTests.cpp`
covering both modified suffix includes and the actual extracted production code.
Deleted test files have no remaining execution dependency.

Configuration follows each helper's actual C++14/C++17, x64, `/MTd` or `/MT`,
enabled assertions and storage-test definitions. clang-tidy 23.1.4 used the real
MSVC/ATL 14.44.35207 and SDK 10.0.19041.0 headers. Cppcheck 2.22.0 used project
headers and the official Windows/ATL/SQLite models for units with those
dependencies, without full SDK/STL/ATL preprocessing.

The two existing portable geometry/adapter fixtures define C++ test doubles and
use the standard model. An initial Windows-model pass substituted its `E_FAIL`
macro into the adapter fixture's own constant, making parsing unusable. Both
arms were rerun with the models matching these fixtures' actual dependencies.
No source or generated body was removed or fabricated for analysis. A launcher
module-path issue was also corrected before the complete final analyses.

There was no timeout, crash, reduced ATL coverage, missing clang dependency,
local include/parsing failure or new diagnostic in the final comparison.
Existing advisory/style diagnostics compare against the real baseline; none
required a new source correction.

## Publication and distribution

Annotated tag `v1.7.0` points to `0fd817249488dc09b47a50e25e6fe0547ffb9ccc`
and selects both distribution channels. The [release workflow](https://github.com/LeBenco/FileSpacer/actions/runs/47214914495)
passed its final **122/122 application regression**, offline documentation,
Release installer build and executable/tag version check. The stable
[GitHub release](https://github.com/LeBenco/FileSpacer/releases/tag/v1.7.0)
was published on 3 December 2026 at 22:38:13 UTC.

The public installer is 74,705,826 bytes, SHA-256
`9b413d983a9f19d019582fb5b123bad33876847ce4ad86b1ce727c53b30fcee1`.
The downloaded update manifest has version `01070000`, the expected release and
installer URLs, and the same installer hash and size. Its own SHA-256 matches
GitHub asset metadata:
`bf766399098f4caee0f6d7229948dd2839b10f2209ce5b0738733de3919e39c6`.

The [post-publication website workflow](https://github.com/LeBenco/FileSpacer/actions/runs/47219462229)
passed and deployed. Its README/link-reference commits `a68db4cf` and `8596aad1`
were fast-forwarded into the local main checkout; application sources are
unchanged from the tag.

In [distribution run 47219462244](https://github.com/LeBenco/FileSpacer/actions/runs/47219462244),
Chocolatey built the package, installed and checked the real 1.7.0 installation
on the disposable runner, uninstalled it successfully and pushed the package.
[Chocolatey 1.7.0](https://community.chocolatey.org/packages/filespacer/1.7.0)
is submitted for moderation; submission does not establish catalogue acceptance.

WinGet validated all three manifests and preserved them in the
[workflow artifact](https://github.com/LeBenco/FileSpacer/actions/runs/47219462244/artifacts/15781057525).
Submission then failed while WingetCreate 1.12.13.0 synchronized
`LeBenco/winget-pkgs`: its generic synchronization failure corresponds to HTTP 422
in the [tool's source](https://github.com/microsoft/winget-create/blob/v1.12.13.0/src/WingetCreateCore/Common/GitHub.cs).
The previous unmerged 1.5.2 PR was closed as superseded; no 1.7.0 PR was found.
The fork's master had no independent commit and was over 7,400 commits behind
upstream. Its ancestry was checked and a normal, non-forcing Git push using the
repository's configured publishing identity fast-forwarded it from `856bb8f8`
to `4b9cc6c1`. The separate temporary Git checkout initially requested an
interactive sign-in; the existing main-checkout Git publishing configuration
completed the push. No credential was extracted or passed manually.

The publishing CLI initially had another account active. Temporarily selecting
its already authenticated `LeBenco` account allowed the normal explicit WinGet
retry; the previously active account was restored afterwards. No global Git
identity or distribution state was rewritten. The approved two release entries
were also retained verbatim while removing a next-section HTML anchor from the
GitHub release notes.

[Retry run 47239037760](https://github.com/LeBenco/FileSpacer/actions/runs/47239037760)
created [WinGet PR 496540](https://github.com/microsoft/winget-pkgs/pull/496540).
Its WinGet submission job completed successfully at 01:03:27 UTC on 4 December.
The three added manifests, including both x64 installation scopes, reference
the correct 1.7.0 installer and verified hash. The queue now records this PR as
submitted; the initial uncertain attempt was resolved through the supported
retry path, not a manual queue reset. Catalogue acceptance remains external.
The CLA check reports "All CLA requirements met"; an initial Needs-CLA label
and bot comment were still present when checked. No agreement was accepted
on the user's behalf.

Only this qualification summary is retained locally from the preparation:
the five VM run directories and temporary analysis/build/synchronization files
were removed after their results were recorded. Existing application build
outputs, unrelated files and the Windows 10 20H2 diagnostic worktree remain.
