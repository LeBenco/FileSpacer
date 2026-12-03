# Native selection-total deltas: prototype qualification

Archived report only: the final decision is **abandoned**, on 3 December 2026.
No prototype source is integrated into main. Implementation descriptions below
refer to `codex/native-selection-deltas` (final report at `1f7575f9`), not to the
current production files. The final closure section supersedes earlier plans
to keep the worktree for manual testing.

2026-12-02, followed up on 2026-12-03. Base: `61efb429`. Prototype:
`3f988704`, `500a146c`, `a519f29c`, on `codex/native-selection-deltas`.
**Integration is not recommended in its current form.** Functional and static
qualification pass, but the complete-workload CPU benefit is not robust across
views and workloads. See the follow-up below. Retained for the requested manual
testing; not merged or published. No changelog or cumulative performance claim.

The separate mixed-metadata experiment was rejected; see the retained
`codex/mixed-metadata-reuse` report at `01d6d2e0`. Its numbers are not gains
of this prototype.

## Result and cost

This Explorer++-inspired adapter reduces repeated selection-size work without
replacing the Shell view. Its useful case is a large, mostly unchanged selection
in a stable filesystem folder. The benefit is narrower than a rendering or
whole-application acceleration claim.

Initial 2 December whole-workload FileSpacer user+kernel CPU reductions:

| Workload | Classic Details | Icons | Modern Details |
| --- | ---: | ---: | --- |
| Initial selection, 128 single-item toggles, observations and close | 18.8% | 5.0% | No gain claimed |
| Same actions plus 32 full selection/reset cycles | 1.5% | 4.4% | No gain claimed |

The cost is 345 added C++ lines across three files, a bounded per-view snapshot,
one optional native content subscription, and qualification of native callbacks.
It is a conditional prototype, not a recommendation to apply these percentages
to normal usage or to the existing cumulative changelog entry.

## Implementation and limits

- `src/FolderWindow.cpp` and `src/FolderWindow.h` on the prototype branch observe documented selection
  notifications at the public `IShellView` window. No child enumeration,
  child subclass, private item payload, or replacement of Shell behavior.
- `src/SelectionDeltaTotals.h` on the prototype branch retains owned
  opaque native identifiers and typed sizes, including unknown and known-zero
  values. Seeding requires a filesystem root with a fixed-drive path and
  128–8,192 selected entries. Limits: 8,192 entries and 2 MiB of identifier/value
  payload, not a promise that total allocator overhead fits in 2 MiB.
- Only a single-item notification corresponding to exactly one public selection
  callback is eligible. Resolve its index immediately through `IFolderView2`,
  verify the live selection bit and prior snapshot membership, and verify the
  selected count before reuse. No deferred index survives a sort.
- Range, all-item, nested, missing or ambiguous notifications invalidate reuse.
  More than 16 changes between status updates also discard the snapshot.
  Modern views lacking these notifications retain the original calculation.
  Grouped views are explicitly excluded with `GetGroupBy`.
- Seeding is lazy: a small change must actually occur first. Full reset/select
  cycles do not repeatedly build a snapshot. Unsupported or oversized snapshots
  disable further attempts for that view.
- Content changes, refresh/filter restarts and root changes disable reuse until
  a new view is created. This conservative policy avoids retaining a value while
  the native view is still processing an asynchronous metadata update.
  Re-enumeration notifications also invalidate the snapshot.
- Revision checks cover root lookup, path lookup, registration and property
  calls. Registration remains local until validated; teardown detaches the old
  subscription and identifier before external cleanup. The original complete
  native calculation remains available. No new polling thread or timer.

## CPU method

Release x64, MSVC/NMAKE `/O2 /MT /W4 /guard:cf`, real Shell in AgentWin11.
Same EXE/DLL pairs throughout both final comparison families; the provider DLL
is byte-identical between arms:

| Artifact | SHA-256 |
| --- | --- |
| Reference EXE | `FECD851431905A58924561410BF344EF6A4ECF05C2394B96F2E4CD890B48670A` |
| Candidate EXE | `7FDC2D3F7DEED0BD625568B4D92709215D3D3C84C49331C57204D694CCCEF83E` |
| Shared provider DLL | `C7AA70B395DB00E99636490A96646E116EE068CDE9A5833BF2C98DFE199AB05A` |

Each arm opens three isolated folders containing 2,048 files of sizes 1–2,048
bytes, total 2,098,176 bytes. Settings: mixed sorting off; classic Details has
column filling enabled, modern Details has it disabled; Icons uses the native
classic view. Focus the unique one-byte file, select all, then alternate native
Ctrl+Space removal/addition for 128 transitions. Expected counts are 2,047 and
2,048, with totals 2,098,175 and 2,098,176. The mixed family additionally performs
32 public `SelectIndex` resets followed by native Ctrl+A.

Name lookup happens before the measured phases. No linear `Select(name)` scan
is included in a reset. Whole-workload CPU starts after initial folder opening
and includes view configuration, seeding, actions, application-side observations
and normal close. It excludes process startup, initial enumeration, fixture
creation and controller CPU. The mixed resets are explicit public automation
operations; they are not claimed to represent every way a user clears selection.

Primary measure: [GetProcessTimes](https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-getprocesstimes)
user+kernel deltas across all FileSpacer threads. Complement:
[QueryProcessCycleTime](https://learn.microsoft.com/en-us/windows/win32/api/realtimeapiset/nf-realtimeapiset-queryprocesscycletime).
No elapsed-time saving is reported, and cycles are not converted into time.
The process handle is acquired before close and retained through exit.

Two reference and two candidate runs per family; arithmetic means below.
CPU times are visibly quantized and variable in this VM. The unchanged modern
control varies in CPU milliseconds while its cycles stay close. Small changes
in that control are not attributed to the optimization. These are bounded
measurements, not statistical confidence intervals or guarantees.

### Mostly unchanged selection: reference/candidate/candidate/reference

| View | Toggle-phase CPU ms, ref → candidate | Phase cycles change | Whole CPU ms, ref → candidate | Whole cycles change |
| --- | ---: | ---: | ---: | ---: |
| Classic Details | 804.7 → 578.1 (−28.2%) | −26.1% | 1,078.1 → 875.0 (−18.8%) | −21.1% |
| Icons | 507.8 → 390.6 (−23.1%) | −33.0% | 1,570.3 → 1,492.2 (−5.0%) | −9.9% |
| Modern Details, control | 742.2 → 687.5 | −1.8% | 843.8 → 851.6 | −1.7% |

Runs, in order: `bb28acf5c8ad48568ab0aa0d95fb08d6`,
`f49fbca201c44c9f8d2af31ac2fb0c9d`, `4c0df2a63ffa45d3a295e320ea78fa17`,
`73b16f5bf87c453787fae0387afb0dc4`.

### Mixed workload: candidate/reference/reference/candidate

| View | Toggle-phase CPU ms, ref → candidate | Phase cycles change | Whole CPU ms, ref → candidate | Whole cycles change |
| --- | ---: | ---: | ---: | ---: |
| Classic Details | 796.9 → 554.7 (−30.4%) | −26.6% | 8,734.4 → 8,601.6 (−1.5%) | −2.6% |
| Icons | 570.3 → 359.4 (−37.0%) | −35.2% | 9,226.6 → 8,820.3 (−4.4%) | −5.1% |
| Modern Details, control | 703.1 → 578.1 | +0.5% | 1,390.6 → 1,273.4 | −0.3% |

Full-reset phase: classic Details CPU 7,656.3 → 7,718.8 ms (+0.8%), cycles −0.3%;
Icons CPU 7,546.9 → 7,390.6 ms (−2.1%), cycles −2.5%.
No material full-reset improvement is claimed. Its cost dominates this family
and explains why a large toggle-phase percentage becomes a small overall gain.

Runs: `b6f38e2496674646a4f65ee41dd69da7`,
`cb83c4650de54300910526bfaf3e8cdb`, `903fe3d44c774487ad2a60df23b35631`,
`158781dd2515488c9dcb02bcb405b057`.

## Functional qualification

Debug builds on AgentWin10 and AgentWin11; real native views, isolated fixtures,
preferences and database. All final selected cases passed, all application
processes exited with code 0, state was restored, production was unchanged,
and cleanup error lists were empty. This is targeted qualification, not a full
regression-catalog run.

| Temporary scenario | Observations on each Windows version |
| --- | --- |
| Native notifications | Modern/mixed Details fallback; classic Details and Icons; Name and descending Size sorts; exact identities and byte totals. 114 checked raw total records. Reuse counters: 44 updates, 44 reads, four seeds across supported scenarios. |
| Content and lifecycle | Modified size without a selection action, deletion/replacement, rename, separate refresh and grouping completions, grouped fallback, zero versus unknown sizes, view-profile changes, filter/reset and normal close. 27 raw records, ten distinct arithmetic/unknown-size witnesses. |
| 2,048-entry boundary | Four small changes, then eight full reset/select cycles: exactly three delta updates, three cache reads and one seed; 22 checked raw total records. |
| 8,194-entry fallback | Small changes leave more than 8,192 selected entries. Zero successful seeds/reads/deltas; native totals remain exact; ten checked raw records. |

Notification/boundary evidence: Win10 `0959c5bf8942493d8c6d98f30086392c`,
Win11 `97567efd5d194979bf43a23fee82f97b` (successful individual cases; their
then-failing grouping scenario was subsequently corrected). Final content/group
scenario: Win10 `95854d8e8e424b5e9873044ef1ebe6e0`, Win11
`60902090465c487cb312fa2c4f7809a3`.

The rounded status string is not an exact-byte oracle. Debug producer records
were checked separately against raw expected counts, bytes and known/unknown
flags, including 18,528/18,527, 22,432/22,431, 18,336, 18,343/18,342 and zero.

Existing Win11 regressions also passed: native selection-label rendering
(`bf0c1e04a1e94d13be80a01a0a05a4b1`), menu/Alt+F4 closure
(`70e4b2d607a54192bbb34434f89277c9`) and spatial persistence
(`932e4f772d55459691a743cc7ada2bb2`). These precede the final Debug raw-total
trace and failed-seed disarm; their unaffected interaction coverage is reused.
The later boundary cases exercise the failed-seed path itself.

A separate native host probe reset the adapter during root lookup, path lookup
and notification registration. All three returned `E_ABORT` without publishing
a snapshot. Real Shell registration was verified, but this preparation probe
does not substitute for the real-view tests above.

### Investigation incidents and corrections

- The first refresh assertion incorrectly assumed selection preservation and
  accepted an old status string before the native refresh completed. Both the
  reference (`8116e9a499c448e6879882f092c24d30`) and candidate
  (`116452623b6f47a7a52923ef591373b2`) clear selection in this profile.
- Grouping then exposed a second missing readiness barrier. It starts another
  enumeration after the refresh; `GetGroupBy` already reports the requested key
  while loading continues. Serial 2 and serial 3 were visible in the producer
  trace. Single selection could be ignored or superseded during that transition.
  The final scenario observes the public `EnumDone` separately for refresh,
  regrouping and filtering, and selects only afterwards. No action retry or
  longer timeout was used to obtain success.
- Filter submission leaves focus on the search button. The failing Ctrl+A did
  not target the file view. The final fixture explicitly activates the native
  view and verifies its keyboard focus before the action.
- The reference does not automatically refresh selected totals for every child
  mutation. Its size-change timeout was not attributed to the new cache.
  A calculation-only reference probe waited for native deletion and invoked
  one owned status timer to isolate that distinction.
- A first multi-pattern regression command selected no cases because the
  launcher accepts one wildcard string. The three existing cases were then
  run separately and passed; the empty selection is not counted as a test.

## Build and static analysis

Debug and Release MSVC/NMAKE builds completed without a new `/W4` warning.
clang-tidy and Cppcheck both completed on the final `FolderWindow.cpp`, covering
both modified headers, with comparison to the original source. Windows x64,
C++14, Debug/CRT/CFG macros, MSVC/ATL 14.44.35207, SDK 10.0.19041.0.
clang-tidy used real SDK/STL/ATL headers with analyzer, bugprone and performance
checks; no crash or ATL template-coverage reduction. Cppcheck used the official
Windows/ATL/SQLite models and local headers, without full system-header parsing;
no local parsing failure or unresolved required macro.

Initial verdict: **REVIEW**, superseded for the retained revision by the new
analyses and compiler checks below. New advisory categories were convertible adjacent parameters
in `read`/`prime`, a widening diagnostic on the constant 2 MiB expression (the
integer product fits), and an unused callback parameter name differing between
declaration and definition. Standard Win32 pointer/flag idioms also occur in the
new code and already have equivalent diagnostics in the baseline. No new
confirmed defect remains. No stylistic rewrite was made to silence these tools.

The revision/registration ownership correction was made during manual review,
then checked by the preparation probe and both analyses. All delivered C++
files have usable coverage; no modified header is omitted.

Temporary qualification helpers, staging cases, binary comparisons and raw VM
reports are retired after extracting this summary. The development worktree,
prototype commits and ordinary Debug/Release builds remain available for testing.

## Integration qualification, 3 December 2026

### Decision and retained code

Do not merge as a general performance improvement. The narrow selection-toggle
benefit remains plausible and is observable, particularly in classic Details.
However, the repeated full-reset Icon workload did not demonstrate an acceptable
consistent result. These are selection/status improvements, not a faster Shell
renderer. Functional PASS is distinct from this failed integration performance
gate.

The original callback implementation is retained, with two local static-analysis
corrections: `863765e9` evaluates the payload limit in `size_t`, and `6c38409c`
omits an unused callback parameter name. Neither changes executable behavior.
An attempted burst bypass (`a3d4abf8`) was withdrawn by `78812f13`; the retained
production source is identical to `6c38409c`. No mode restriction, new control
discovery, longer timer, weakened freshness rule or replacement view was added.

### New CPU comparisons

The existing isolated regression transport was reused. Separate matching
Release EXE/DLL pairs ran reference/candidate/candidate/reference. The provider
DLL was byte-identical across arms. Each case used three 2,048-file folders,
classic Details, Icons and modern Details, 128 real Ctrl+Space toggles and either
zero or 32 public single-item resets followed by native Ctrl+A. Exact final
selection identities, focus, selected counts and normal exit were checked.

Compared with the initial experiment, the new runner explicitly waits for the
requested classic/modern profile, sorts by Name before resolving the reset
index, and checks all final selected identities. Whole-process intervals start
after initial opening and include configuration, actions, observations and
normal closure. They exclude fixture creation, initial opening and driver CPU.
No elapsed-time gain is reported. The new and old figures are not interchangeable
or arithmetically additive.

The first Windows 10 comparison used the retained callback code plus the two
header corrections (source equivalent to `6c38409c`):

| Workload / view | Whole process CPU ms, ref → candidate | Whole process cycles change |
| --- | ---: | ---: |
| Mostly unchanged, classic Details | 531.3 → 398.4 | −16.8% |
| Mostly unchanged, Icons | 2,023.4 → 1,992.2 | −7.5% |
| Mixed resets, classic Details | 8,539.1 → 8,539.1 | −2.2% |
| Mixed resets, Icons | 9,648.4 → 10,226.6 | +3.8% |

Windows 10's process-time counter reported zero CPU throughout the short toggle
phases while process cycles advanced substantially. These raw whole-interval
millisecond readings therefore do not support a precise toggle CPU-time gain.
The mixed Icon result also fails to establish an improvement.

A second complete ABBA on both systems tested the burst-bypass revision:

| Windows / workload / view | Whole process CPU ms, ref → candidate | Whole process cycles change |
| --- | ---: | ---: |
| 10, mostly unchanged, classic Details | 398.4 → 515.6 | −12.0% |
| 10, mostly unchanged, Icons | 2,093.8 → 2,101.6 | −6.0% |
| 10, mixed resets, classic Details | 9,421.9 → 9,023.4 | −5.5% |
| 10, mixed resets, Icons | 10,218.8 → 11,601.6 | +10.1% |
| 11, mostly unchanged, classic Details | 1,445.3 → 1,273.4 | −12.9% |
| 11, mostly unchanged, Icons | 2,460.9 → 2,187.5 | −7.1% |
| 11, mixed resets, classic Details | 11,929.7 → 11,335.9 | −4.9% |
| 11, mixed resets, Icons | 12,507.8 → 14,796.9 | +16.9% |

For that revision, mixed Icon mean CPU increased 13.5% on Windows 10 and 18.3%
on Windows 11. These are observed means of two runs per arm, not universal
regression percentages or confidence intervals. Controls also vary: modern
Details mixed cycles changed +11.7% on Windows 10, but only +0.02% on Windows 11
while its CPU milliseconds changed +11.5%. No gain is attributed to modern
Details, and small millisecond movements are not treated as conclusive.

Provenance:

- New reference EXE: `8BB8197AD8220F0F7FA6E8D4CCE4563A08D986EFEBEB52F96168BD952700D843`.
- First candidate EXE: `1E5EB7BD25163738E12E2EA34BB85E43054E45B69842DCBB0551429A858B031E`.
- Withdrawn bypass EXE: `8277508D738076F21F6B7D91C2D5097BDCC5E277D3A27FAEB12378A05B7E355C`.
- Shared provider: `C7AA70B395DB00E99636490A96646E116EE068CDE9A5833BF2C98DFE199AB05A`.

### Diagnosis and remaining uncertainty

A reduced real-Shell Debug probe used four small changes and four full resets.
Classic Details and Icons each showed one successful seed, three delta updates
and three reads: repeated snapshot construction was not the cause in this
scenario. A second probe counted 19 eligible notification-code deliveries and
18 actual state changes per supported process, with zero burst-bypass hits.
Modern Details had no eligible notification-code deliveries. These are Debug
observations, not a guarantee of every Release notification sequence.

The bypass did not justify its extra path and was removed. The probes do not
isolate a single procedure responsible for the complete-workload difference;
in particular they do not prove a specific deferred Shell/persistence cause.
The correct conclusion is insufficient performance qualification, rather than
inventing a cause or publishing a general acceleration. A Details-only design
would be a separate scope decision with its own transition qualification.

### Functional coverage and static verdict

The existing `13-preferences/11-StatutSelection` case now includes classic
Details. Debug producer records verify exact totals 13,901, 143,949 and 148,045
bytes, including a changed file size with unchanged selection. Positive
seed/read/delta counters ensure the optional path actually ran. Existing modern,
mixed-provider, unknown-size, known-zero and single-selection cases remain.
The final retained Debug code passed this case on both Windows 10 and 11.

A real two-window Windows 11 scenario passed: seed the cache, activate another
folder, modify a selected file, reactivate the original folder, and verify exact
totals 21,070/21,069 bytes and unchanged selected identities/focus. The native
preview/cancel/owner-close case also passed. Earlier boundary, grouping,
refresh, filtering and reentrancy evidence above remains identified by its
original revision; it is not presented as newly rerun coverage.

This follow-up ran 23 VM launches and 35 selected case executions: 24 CPU cases
and 11 targeted functional/diagnostic cases. Every runner returned zero with
PASS, restored isolated state, unchanged production state and no cleanup errors.
These are not a full regression-catalog run, and CPU case PASS does not certify
lower CPU consumption. No host UI was controlled.

Normal retained Debug and Release builds passed without new `/W4` warnings.
Fresh clang-tidy and Cppcheck runs cover `FolderWindow.cpp`, `FolderWindow.h` and
`SelectionDeltaTotals.h` with the real x64/C++14/Debug configuration, SDK
10.0.19041.0 and MSVC/ATL 14.44.35207. Both completed without parsing failure,
missing dependencies or reduced ATL coverage. **Final static verdict: PASS.**

The widening and unused-name diagnostics were corrected. The only remaining
new tool messages are the two adjacent-output-reference warnings in `read` and
`prime`. They are confirmed false positives: real MSVC compilation accepts the
correct calls and rejects both permutations with C2664; `std::is_convertible`
also rejects conversion in either direction between `ULONGLONG&` and `bool&`.
No warning was suppressed and no ambiguous diagnostic remains unresolved.

All temporary source instrumentation, workload stages, binary comparisons,
generated helpers and raw VM packages/reports were retired after this summary.
Only ordinary Debug/Release builds, the permanent status-case extension and this
summary remain. Retained EXE hashes after normal rebuild:

- Debug: `1344B9203525295D6CFD0A3223C7595A2EA52F08D8686E28F5FFC4CFE475F75D`.
- Release: `4DB90679138341408651C7265B5DF943F0430D5D9830F1E127F321206897FB07`.

The worktree and prototype history remain for manual testing. Main, changelog,
cumulative performance figures and other worktrees are unchanged. No merge,
installer, push or release was performed.

## Bounded cost-attribution follow-up, 3 December 2026

### Question and method

Investigate the unexplained mixed-reset Icon overhead without adding another
optimization. This follow-up tests the retained implementation, source equivalent
to `6c38409c`, without the withdrawn burst bypass. It does not recreate that
withdrawn binary or the previous multi-view, cross-Windows execution schedule.

Temporary Release probes measured application process user plus kernel CPU and
process cycles through normal exit. Driver CPU is excluded. Elapsed waits are
not counted as CPU time; application CPU spent during them remains included.
A launch-time switch in one executable disables the entire
optional observer/snapshot path, including registration, priming, reuse and its
extra invalidation. The same executable therefore supports off/on/on/off
comparison without changing its code layout. All runs used the real Shell in
AgentWin11, one 2,048-file classic Icon folder, Name order, exact final selected
identities and focus, and isolated test state. No host UI was controlled.

The probe counts accepted public selection callbacks, snapshot primes/reads,
direct totals calculations, persistence requests, successful store writes and
actual icon-position captures. Own observer work is sampled around its processing,
excluding the forwarded native procedure. Thread-time readings on such short
scopes are too coarse for precise attribution; cycles are a complementary
observation, not a conversion to CPU milliseconds. Nested persistence/capture
scopes must not be added as independent costs. Probe overhead is included in
the measured application; this is a diagnostic comparison, not a product gain.

### Same-executable results

Each row contains two runs per arm, in off/on/on/off order. Short cases use four
native Ctrl+Space toggles and 16 public single-item resets followed by native
Ctrl+A. Both wait 350 ms before the reset phase; the settled case additionally
waits 350 ms after each complete selection. The long case uses the original
128 toggles and 32 resets without these added waits.

| Workload / interval | Process CPU ms, off → on | Process cycles change |
| --- | ---: | ---: |
| Short rapid, resets through exit | 4,031.3 → 4,070.3 | +0.11% |
| Short settled, resets through exit | 4,070.3 → 4,054.7 | −0.52% |
| Long, configuration/actions through exit | 9,148.4 → 8,968.8 | −1.90% |
| Long, resets through exit | 7,562.5 → 7,562.5 | +0.46% |

The long complete-interval CPU difference is −1.96%. Individual off readings
are 9,078.125/9,218.75 ms; on readings are 9,062.5/8,875 ms. These two-run means
do not establish a general gain or a confidence interval. Short whole-lifetime
CPU means also stay close: rapid 5,531.3 → 5,554.7 ms, settled
5,554.7 → 5,468.8 ms. The previous +18.3% is not reproduced here.

Every long run has 133,380 accepted public selection callbacks, seven persistence
requests and two successful store writes. Every short run has 67,626 callbacks
and two writes; rapid has eight persistence requests, settled has 23, independent
of activation. All measured views actually have AutoArrange enabled and snapping
disabled. There are **zero icon-position captures** in either arm: the spatial
capture path is ineligible for this profile. Neither extra captures nor extra
save requests/writes explain the cost of this measured workload.

The enabled long runs each build one snapshot and reuse it 127 times; direct
totals calculations fall from 161 to 33. Their 228 measured observer deliveries
consume 24,942,809 and 23,732,038 own cycles, about 0.07% of complete-interval
process cycles. Persistence scopes consume roughly 6–9 million cycles per long
run, also far below the process total of approximately 36 billion. The observer's
measured direct work cannot explain a penalty of the earlier magnitude in these
runs. This is not a bound on indirect native work or every possible notification
sequence.

### Compiled-reference control and conclusion

A further main/prototype-off/prototype-off/main comparison used main `61efb429`
with matching shared persistence/capture probes and accepted-callback/direct-sum
probes. Both arms disable the optional mechanism. Complete-interval CPU means
are 9,179.7 → 9,085.9 ms (−1.02%), cycles 36,847,238,318 → 36,529,054,534
(−0.86%). Reset-through-exit CPU is 7,609.4 → 7,531.3 ms. Callback, save and
capture counts remain identical. This control does not reveal a large penalty
from the retained compiled prototype either.

The suspected capture/persistence explanation is ruled out for the measured
automatic Icon profile. The retained observer's direct cost is small, and a
large regression is not reproduced under these controls. The cause of the
earlier difference remains **unresolved**: execution schedule, withdrawn-revision
behavior and other protocol/environment differences have not been causally
separated. Do not recast the old +18.3% as proven observer overhead, claim an
environmental cause, or publish the small new differences as a general speedup.
No production correction is justified by this diagnosis. Integration remains
withheld; main and the changelog are unchanged.

### Validation and retained evidence

The three ABBA comparisons comprise 12 VM launches and 16 selected CPU-case
executions. Every result is PASS with runner exit zero, restored isolated state,
unchanged production state and no cleanup error. All probe API failure counters
are zero. CPU-case PASS covers workload execution and assertions, not a
performance acceptance verdict.

Instrumented EXE SHA-256 values:

- Retained prototype, same binary on/off:
  `D8F2D2BEC5C2AC3FB5B544A590D10E39D61BAB525063CF096027ED132850DF43`.
- Main control:
  `F111120AFF03C173931F32BB42D03E0D733E34A9D744558DAB28C795955E32BE`.
- Shared provider:
  `C7AA70B395DB00E99636490A96646E116EE068CDE9A5833BF2C98DFE199AB05A`.

All temporary source changes are restored byte-for-byte to the retained revision.
Normal Debug and Release rebuilds complete without a new `/W4` warning. There is
no net C++ change in this follow-up; the previously reported static PASS applies
to the unchanged retained code, and neither analyzer is presented as newly run.
The normal Debug build passes the existing Windows 11
`13-preferences/11-StatutSelection` case, including exact producer totals,
cache-path activation and selected-size invalidation. Run
`f222fbe3f1cb4e9aab48f5f7450258ea` returns PASS/exit zero with restored state,
unchanged production state and no cleanup error. This brings this follow-up to
13 VM launches and 17 selected case executions; no full regression suite or
new Windows 10 qualification is claimed.

Temporary instrumentation, workload stages, binary controls and raw diagnostic
packages are retired after extracting this summary. The development worktree,
prototype history and normal Debug/Release builds remain available. Final
uninstrumented EXE SHA-256 values:

- Debug: `5B5890ADA917B5F6EA06569574DFAF1DBAA4F6E722B755E05DB4B4783DDC1C99`.
- Release: `3D6BCF742510A5B53CF176FD94861AE4B4956BFF9DEE3C1496DBDC91EBA3843E`.

## Closure: abandoned, 3 December 2026

The user elected to abandon this prototype after the bounded diagnosis. Its
benefit is too narrow and inconsistent across complete workloads to justify the
observer, snapshot freshness and compatibility maintenance. The old large CPU
difference remains unexplained; this closure does not turn it into a confirmed
code defect or claim a general performance gain.

No prototype production code or prototype-specific regression is integrated into
main. This report and all implementation history remain on branch
`codex/native-selection-deltas`. The dedicated worktree is retired after checking
that it is clean, no process uses its target EXE/DLL files, and its only ignored
material consists of regenerable ordinary Debug/Release builds. No binary archive
is retained and the changelog is unchanged. Earlier references above to keeping
the worktree describe the qualification state before this final decision.
