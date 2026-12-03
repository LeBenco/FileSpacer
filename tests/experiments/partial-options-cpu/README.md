# Partial native option reads: qualification and withdrawal

2026-12-02. Tablacus audit candidate T1. Base: `61efb429`.

## Decision

**Do not adopt.** Requested-field reads remove unnecessary getters, but the
complete FileSpacer workloads show no material CPU reduction beyond observed
variation. No change to main, Shell behavior, the changelog or cumulative gains.

Prototype history remains available: production change `178f1b18`, contract
instrumentation `fb19394c`, assertions `04a2234f`, runner `156a7b80`.
Withdrawal `3fb12197` restores all four files to their original bytes.
The worktree is retained; only this useful summary remains at its tip.
The separate native-selection-delta prototype is unaffected.

## Change tried

`ShellViewSettings.cpp` gained an internal requested-field capture helper.
Public `captureOptions` retained full capture for persistence. `restoreOptions`
read only the parts present in the requested snapshot and queried
`IColumnManager` for writes only when a column write was actually required.
No public interface, view implementation, timer or dependency was changed.

Unsupported getters still left the observed part absent, so the existing
setter/retry path remained active. Mode changes still forced replay of the
other requested settings that native mode application might reset.

The existing extracted-production contract fixture counted reads. Partial
Mode/Flags restorations made exactly those two reads, without column-manager,
width, sort or group reads. A stronger case returned matching output values
with failed getter HRESULTs and verified that setters were nevertheless used.
This is a test of compiled decision logic with the existing simulated
interfaces, not a performance result from the real Shell.

## Functional qualification

MSVC/NMAKE Debug and Release builds completed without a new `/W4` warning.
The actual Shell persistence and preview/cancel tests passed on both dedicated
VMs. No host keyboard/mouse interaction or user-data reset was used.

| Check | AgentWin11 run | AgentWin10 run |
| --- | --- | --- |
| View-state contract | `4017183af0d84ee0a34dc1496f45e2b3`; strengthened failed-getter case `f41de65d716348a3ba8499f6fe923877` | `0621ff4f714a4071a32db87fe6ad9478` |
| `18-vue-shell-native/02-Persistance` | `92ab0fa84f404655aaa0f45a0149b638` | `6a0b113056a04ef48afa3388d5ddaf0a` |
| `28-apercu-affichage/01-Apercu` | `9a50ca0e42f7431ab1f98357a487ca94` | `98573a3a57e74a1cbd73adb528fb7028` |

The native cases cover complete settings, columns, sort/group, selection/focus,
icon positions, preview cancellation, owner closure and reopening. The contract
runner exercised 12 scenarios. The final stronger simulated getter-failure case
was run on Win11; its logic has no OS-specific branch.

All successful VM runs restored state, left production unchanged and reported
empty cleanup error lists. These are targeted checks, not a full regression run.

## Application CPU comparison

Release x64 `/O2 /MT /W4 /guard:cf`, real FileSpacer in AgentWin11. Four runs in
reference/candidate/candidate/reference order, two samples per arm. App handles
were held through normal exit. Primary measure: FileSpacer process user+kernel
time from `GetProcessTimes`; complementary process cycles from
`QueryProcessCycleTime`. Driver CPU and elapsed/descheduled time are not gains.
The provider DLL was identical between arms.

| Artifact | SHA-256 |
| --- | --- |
| Reference EXE | `FA1AD55753693FFB07FBF58C22026359E9720564A79FF6A0158E34B8DC380B2C` |
| Candidate EXE | `4A1BAB778659F759DFD33CFCCBB9EA59F14728214FADCDF38FAF9CD1CF86A9FD` |
| Shared DLL | `0F2C6C0F885A913EDC70EA7A983E472C4BBB888F87CAFF31218E6CA31702C072` |

Three complete workloads per run:

- **Preview/cancel:** 300 files, automatic icon arrangement, full selection;
  one unmeasured warm-up, then 32 cycles through native extra-large and medium
  icon previews and cancellation. Exact selected identities and focus were
  checked. Measured CPU includes app-side observations and normal close;
  initial startup, setup and warm-up are excluded.
- **Saved Icons opening:** seed the saved presentation of a 36-file folder,
  then open and close it in 16 new processes. Capture entire process-lifetime
  CPU, including startup, deferred work, observations and normal exit.
- **Saved classic Details opening:** same 16-process workload, with column
  filling enabled. Mode, size and exact folder identities were checked after
  reopening. Selection/focus persistence was not invented as a new requirement.

Mixed sorting was off. Files, preferences and databases were isolated. All
application exits were zero, both cases passed in all four arms, state was
restored, production was unchanged and cleanup lists were empty.

| Workload | Mean CPU ms reference | Mean CPU ms candidate | CPU change | Process cycles change |
| --- | ---: | ---: | ---: | ---: |
| 32 preview/cancel cycles | 3,070.313 | 3,078.125 | +0.254% | −0.539% |
| 16 saved Icons openings | 17,812.500 | 17,656.250 | −0.877% | −0.148% |
| 16 saved classic Details openings | 7,156.250 | 7,304.688 | +2.074% | +0.180% |

CPU samples, reference versus candidate:

| Workload | Reference CPU ms | Candidate CPU ms |
| --- | --- | --- |
| Preview/cancel | 2,921.875; 3,218.750 | 3,093.750; 3,062.500 |
| Icons opening | 17,437.500; 18,187.500 | 17,593.750; 17,718.750 |
| Details opening | 6,796.875; 7,515.625 | 7,375.000; 7,234.375 |

The reference variation exceeds the mean differences. Cycles are nearly flat,
and the sign is not consistent across the three workloads. Removed getters do
not establish a meaningful application improvement, so the candidate is retired.

Runs: `308a0e7fc9e84311acaff572cf501468`,
`394d3d9813884176b431141ce61675dc`, `709288547ab843279cb634aff06c0199`,
`c3d0075450e2402c8805f848fde48a51`.
The copied preview script's summary retained a stale `Rounds=8` label. Every
CSV contains 32 actual measured rows; the table uses the executed count and
the corresponding process deltas. No action count changed between arms.

## Static analysis and investigation notes

Prototype verdict: **PASS**. clang-tidy and Cppcheck both completed usefully on
the production translation unit and the generated contract unit covering the
modified fixture header and assertions, with comparisons against both original
units. No new diagnostic was found. Existing SDK enum-range, flag and vector
style warnings were not changed.

Production configuration: Windows x64, C++14, Debug/CRT/CFG macros, real
MSVC/ATL 14.44.35207 and SDK 10.0.19041.0 for clang-tidy; official Windows,
ATL and SQLite models for Cppcheck, without full system-header parsing.
The existing contract fixture uses C++17 and its own simulated interfaces.
Its Cppcheck run uses the standard model, not native Windows/ATL models:
their `E_FAIL` macro collided with the fixture's declared constant and made
the first configuration unparseable. Both contract analyses were rerun with
the appropriate configuration and compared with the original fixture.
No SDK stubs or production branches were introduced to obtain a result.

The first contract launch stopped before test execution because the script's
UTF-8 BOM had been misencoded during editing. Original encodings were restored
and the runner passed. A standalone preparation command initially inherited an
incorrect PowerShell module path; preparation and analysis were rerun with the
Windows PowerShell module directory. Neither preparation failure is a test PASS.

After withdrawal, production and permanent tests match `61efb429`. Temporary
staging scripts, binaries, CSVs and raw reports are retired; no archive or new
permanent test infrastructure is retained. The next unqualified Tablacus
candidate remains T2, notification/presentation inspection batching.
