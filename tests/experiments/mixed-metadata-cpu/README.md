# Mixed-sort metadata reuse experiment — 2 December 2026

## Decision and retained state

Do not adopt the tested variant. It preserved the native results in targeted
qualification, but offered no net application CPU saving after removing a
measurement-driver distortion. The last balanced control consumed about 0.5%
more application CPU and 2.5% more process cycles when reuse was enabled. The
size-sorted selection phase consumed more cycles in both enabled runs than in
either disabled run. This rejects this implementation; it is not a proof about
every possible metadata cache.

Branch: `codex/mixed-metadata-reuse`, based on `61efb429`.
Prototype: `ddf7a63f`; withdrawal: `6d126d65`.
Only `MixedFolderProvider.cpp` changed in production. Its current contents are
restored exactly to the base. Main, the Shell view and the changelog are unchanged;
no merge, push or release occurred. The worktree remains available. Temporary
probes, binaries, copied sources, staging cases and raw logs were removed after
extracting this useful summary. No evidence archive is retained.

## What was tried

Explorer++ audit candidate E2: reuse eligible values from the existing per-view
mixed-sort cache for typed metadata reads. The existing pointer-hint lookup cannot
serve cloned PIDLs directly. The candidate lazily built a byte-verified hash index
for `PKEY_Size`, borrowing stable primary-map nodes under the cache mutex. The
index was cleared before those nodes were removed or invalidated. Its accounted
payload shared the existing 2 MiB limit; container/allocator overhead was extra.

Only successful native `VT_UI8`, `VT_EMPTY` and `VT_NULL` results whose conversion
preserved the original type were eligible. No Name/Date representation conversion
or formatted-column substitution was attempted. Metadata-only objects never
searched for a view-cache association. `SFGAO_VALIDATE` invalidated values before
and after delegation, in addition to the existing notifications, enumeration,
rename and close invalidation. There were no new timers or workers.

Clean candidate source SHA256:
`1824AF83FB3C70C86C557F992AD01581A5701A628E9FA27976033C605C343F76`.

## Actual caller attribution

The initial temporary Debug probe ran the existing mixed Name/Date/Size sort
workload, followed by eight full-selection/reset cycles over 2,048 items
(1,024 files, 1,024 directories). It continued to return native values unchanged.
Run `04ca016886a8468a817acf472c22681e` passed.

- Comparator cache: 1,812,500 hits, 8,192 cumulative misses; three invalidations.
- Typed Size reads: 16,384, all on the view thread; all could match a retained
  value by owned PIDL bytes, none by the existing address hint. Half returned
  `VT_UI8`, half `VT_EMPTY`; no failures.
- Typed Name/Date reads: zero at these provider entry points.
- Formatted Name/Date/Size calls: one each; these did not produce reuse matches.
  Other formatted calls numbered 333, including one native failure.
- No validation requests or cycle-counter failures occurred in that workload.

The native typed Size calls accumulated 30,763,586 diagnostic thread cycles.
Instrumentation and its full-cache scans affect this result; it is not an
uninstrumented application benchmark or a strict global saving bound. These
entry-point counts are not a census of all Shell property work.

The candidate's real-application Debug run
`e47d73733436403d89d5692ec31f5721` passed with **16,384 reuse hits, zero misses,
one index build**, and the same exact primary sorting order and expected totals.

## Native-contract qualification

A real Shell-view helper compared native and candidate HRESULTs, VARIANT types
and values for Size, Name and Date. It exercised cloned identifiers, a zero-byte
file, an ordinary nonempty file, a directory with absent Size, cold reads,
repeated hot reads, explicit `SFGAO_VALIDATE` and enumeration invalidation.
The final clean Debug candidate passed:
`a85b4b73f496409591566027320dbc7d`.
An earlier successful contract run was `6b2d0bff16494659990f6f4004327bc6`.
The fixture did not force a native `VT_NULL` result or all possible error codes.

The first contract attempt (`9bc90e744f9f427bb6a8f0614debd84d`) failed before
execution because the copied launcher explicitly requested a Release helper in
a Debug package. Removing that mismatch made preparation and execution agree.
This was a harness failure, not a native-contract PASS or product defect.

The complete default regression suite, Windows 10, remote/custom providers,
capacity exhaustion and adversarial reused-address sequences were not qualified
for adoption: the performance gate rejected the candidate. Existing permanent
tests were neither removed nor reclassified. No new permanent case was added.
All collected VM results restored test state, left installed production data
unchanged and reported no cleanup errors.

## CPU measurement and the driver distortion

All application comparisons used standard x64 MSVC Release `/O2 /MT /W4 /guard:cf`
and the dedicated AgentWin11 transport. `GetProcessTimes` counted FileSpacer user
plus kernel CPU across its threads; driver CPU, other processes, waiting and
elapsed duration were excluded. Process cycles were complementary. Observations
which make FileSpacer do work still consume FileSpacer CPU and must be considered
when interpreting a test driver.

The first ABBA comparison used 12 target sorts, 12 reset sorts, and two blocks of
32 full selections after single-item resets. Reference mean CPU was 17,687.500 ms;
candidate mean was 16,585.938 ms, an apparent 6.23% reduction. That number is **not
retained as an optimization gain**.

A common EXE/DLL with a temporary startup switch then ran disabled/enabled/enabled/
disabled, followed by the reversed sequence. Every process's actual switch state
was verified in its log; the binaries were byte-identical across those modes.
The first block's apparent CPU reduction was 4.49%; the reversed block instead
increased CPU about 0.52%. The first block also appeared to reduce CPU in a phase
where no retained Size value was available. This was insufficient evidence of a
reproducible feature gain.

An additional Debug attribution of the exact two-phase workload proved:
`sizeEntries=0`, `readable=0` at its first Size request; first hit at request
65,537, exactly after the 32 * 2,048 initial reads. Run
`62bddf7a862842d99409a79a7e413134` passed.

Review of the driver then identified a material distortion: its repeated
`Select(name)` searched each preceding item through COM. After ascending Size
sorting, `item-0000.txt` occupied index 1,024 behind the directories, so every
reset generated more than a thousand unrelated item/name requests. Before that
sort, it was index zero. Those extra requests were charged correctly to the app,
but did not represent the intended reset gesture or the metadata reuse cost.
The old protocols remain diagnostics, not user-facing gain evidence.

The corrected driver resolved the reset identity once outside each measured
selection interval and then called public `SelectIndex`. Indices remained stable
during the controlled fixture's phase, and every reset still required the unique
one-byte-file status, followed by the full 2,048-item / 1 MiB status. The lookup
itself was timed separately: zero CPU ticks at index zero; 140.625–234.375 ms
at index 1,024. No assertion was weakened or action repeated to obtain PASS.

## Corrected same-binary application control

128 full-selection/reset cycles per condition, first without prior Size sorting,
then after an ascending Size sort. The Size index's first construction was included.
The full interval also included the single sort, its order check, the two one-time
identity resolutions, deferred work and normal exit. The selection-phase figures
exclude those precondition lookups. Four runs passed in off/on/on/off order.

| Mode | No-Size-cache phase CPU ms | Size-sorted phase CPU ms | Whole CPU ms | Whole process cycles |
| --- | ---: | ---: | ---: | ---: |
| Off 1 | 2,203.125 | 2,312.500 | 5,281.250 | 19,619,213,792 |
| On 1 | 1,984.375 | 2,515.625 | 5,218.750 | 19,969,299,580 |
| On 2 | 2,140.625 | 2,250.000 | 5,078.125 | 20,366,466,190 |
| Off 2 | 2,203.125 | 2,000.000 | 4,968.750 | 19,734,665,175 |
| Off mean | 2,203.125 | 2,156.250 | 5,125.000 | 19,676,939,484 |
| On mean | 2,062.500 | 2,382.813 | 5,148.438 | 20,167,882,885 |

Whole CPU **+0.46%**, whole cycles **+2.50%**. Size-sorted phase CPU **+10.51%**,
cycles **+3.96%**. Both enabled Size-phase cycle samples (8.970 / 8.992 billion)
exceeded both disabled samples (8.547 / 8.731 billion). The phase with no Size
reuse had CPU-time variation but about 1.03% more cycles on average. These are
consumed-CPU changes, not utilization percentage points or general rendering gains.
With two runs per mode, the CPU-time percentages are descriptive rather than
statistical guarantees. They provide no basis to retain the cache as an acceleration.

Corrected runs, in order:
`400b92c82c6045bdb50eda04c99de29d`, `48ca4ab02d6f4a0a901b14bfe5167ceb`,
`90f03f3a68d4456f8851860555092638`, `3dfb9f7df5a34fb583f19116278c0ddf`.
Common EXE SHA256: `44B9697C66A136C6972EF61AD3AFF68E8D1AF1C75497B28C793BB4252B03F3C9`.
Common DLL SHA256: `66827AB8EE67FF8B2FFC83DA7B9AC9A0A137BCA47178811F90F457045C6AA2F9`.
The startup switch and its output were temporary and are absent from the source
prototype retained in Git. They are not a shipped preference or public API.

Original reference pair: EXE `A273AB19B164555BD791569A093FEFE610A30FCFB7985C7744FBB673610F66C5`,
DLL `DA393055A23401F8985C36BE33CF17973977BCDE7C86569D555C538CE50D9A45`.
Original candidate pair: EXE `4338236705C5EAB3105D4A98DD5DB718FDA0AC156E8D8DBEF9910CF76F9BEAE8`,
DLL `D09053FB021B2D512468B50563282780FCA69CE02C4CEBD7325C5484FF567CBA`.

## Supplementary procedure measurement

The separate real-provider helper alternated four paired batches of 786,432 Size
reads over three hot identities, after priming the index. Mean thread CPU:
121.094 ms for reuse versus 109.375 ms for the direct native reader (**+10.71%**).
Mean thread cycles: 477,721,941 versus 427,936,711 (**+11.63%**).
Run `81cd7e946fc34a4b90424584d24bf814` passed, including the native-value checks.
This auxiliary host is not FileSpacer. Its native reference omits the original
provider's forwarding call and its tiny working set differs from a large view;
it is attribution evidence, not the primary application result.

## Build and static analysis

Reference, candidate and diagnostic-control Release builds passed. Final clean
candidate Debug build passed without a new `/W4` warning. Source and temporary
native helpers used the repository's MSVC/NMAKE and preparation mechanisms.

**Prototype static-analysis verdict: REVIEW.** clang-tidy and Cppcheck both
completed independently on the final `MixedFolderProvider.cpp`, with original-source
comparison, and on both temporary native helper units. There were no changed
headers or insufficiently analyzed delivered files.

clang-tidy 23.1.4 used the real MSVC/ATL 14.44.35207 and SDK 10.0.19041.0 headers,
Windows x64/C++14, the producer's Debug/CRT/CFG/strict-PIDL macros and each helper's
actual Debug/Release configuration. Checks were `clang-analyzer-*`, `bugprone-*`
and `performance-*`; no ATL crash or reduced analyzer coverage occurred.
Cppcheck 2.22 used win64/C++14, matching macros, exhaustive analysis and official
Windows/ATL/SQLite models, with local includes rather than full system headers.
No local parsing or unknown-macro failure compromised these analyses.

The producer's new advisory is implicit widening of the bounded constant 2 MiB
expression. Helper advisories concern the copied window-data pointer casts and
signed Windows flag combinations. They do not establish new defects, but retain
REVIEW under project policy; code was not changed solely to silence style reports.
The native/ATL lifetime diagnostics also occurred in the unchanged baseline.
No new confirmed defect remained and no static-analysis correction was necessary.
The initial attribution-only scan additionally received an algorithm-style advisory;
that temporary scan was removed. The original source is restored at the branch tip.

Public contracts checked: [GetDetailsEx](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-ishellfolder2-getdetailsex),
[SFGAO_VALIDATE](https://learn.microsoft.com/en-us/windows/win32/shell/sfgao),
[thread cycles](https://learn.microsoft.com/en-us/windows/win32/api/realtimeapiset/nf-realtimeapiset-querythreadcycletime).
