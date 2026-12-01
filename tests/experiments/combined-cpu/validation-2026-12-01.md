# Final validation of the performance series

**All 150 planned unique cases are validated**, 75 on each dedicated Windows
version. The production tree is `37a7e175`. The initial matrix produced 149 PASS,
no FAIL and one foreground-prerequisite BLOCKED. That blocker was diagnosed and
the unchanged case subsequently passed in its original ordering and alone.
Initial results and both blockers remain preserved, rather than being rewritten
as successful first attempts.

The selected scope is all 34 Internal application cases and 41 UI cases per VM:
storage/recovery, Alt movement and resizing, closure, activation, selection-label
rendering, View preview/placement/spacing, mixed sorting and wheel zoom. It is
not the full regression catalog. `measurements/final-functional-plan.json`
contains the exact list; `validation-2026-12-01.json` records every final unique
case and its run identity. The complete native Shell persistence case passes on
both systems, with actual selection, focus, coordinates and filtering checks.

## Windows 10 case 15: prerequisite diagnosis and confirmation

In initial run `a392533169434af1b74a53f5079162a1`, direct foreground activation was
refused. All 77 candidate caption points were covered by console HWND 5309524.
A read-only inventory identifies that exact handle as `cmd.exe` PID 5648,
created on 25 November, parent Explorer PID 4144. Its frame covers the target
caption. It is not the scenario process; the scenario has no console window.
The tested drag had not started.

After minimizing only that identified console, ordered run
`cabd373eb9084ce1ad09cb205f06fac9` exposed a second covering window. Its DirectUI
child 23921730 belongs to Explorer frame 38208326, titled `Kit-Windows10-v1`.
The second read-only inventory maps both handles to Explorer PID 4144. It also
identifies an older PowerShell console and the Settings application frame,
overlapping the target region behind Explorer.

The known console and these three independently identified old application
frames were minimized before restarting the product cases. Each action
rechecked the exact handle, class, owning PID and process identity. No process
was stopped, foreground forced, failed gesture retried or assertion weakened.
Taskbar, desktop and system input windows were left alone. There is no permanent
product, test or controller change from this diagnosis.

- `2ad6c9580f5446b5a8a71015b18210a5`: original cases 10 then 15 PASS. Direct
  activation is still refused in case 15; its original verified caption-click
  fallback succeeds at (322,171). The real malformed-data warning, native drag,
  usable view, normal exit and post-close SQL/reference/history checks all pass.
- `e592ae5b035a462e8b9ac7b3a6c4d133`: original case 15 alone PASS, with no further
  desktop preparation and no diagnostic instrumentation in the passing path.

The original case source hashes match their packaged copies. Follow-up runs
report no cleanup errors, restored isolated state and unchanged production data.
Windows 11 passes case 15 in the original 75-case campaign. The final unique-case
result combines the preserved initial matrix with these explicit confirmations.

## Builds, CPU controls and static analysis

Normal Debug and Release MSVC/NMAKE builds pass without new `/W4` warnings.
Temporary Menu preview probes were removed byte-for-byte before rebuilding the
normal Debug binary and building the final Release pair. No additional product
C++ optimization was retained from the preview-cost investigation.

All 32 final Release application CPU comparisons pass. The separate complete
free-placement preview control also passes, run
`2182e610686c4f6f895a584060ab46d4`, with exact selection/focus and normal exit.
That correctness control and the diagnostic CPU scopes are excluded from the
cumulative comparison. See [results and scope](README.md).

The latest C++ change, the unchanged complete-selection proof, has static
verdict **PASS**: clang-tidy and Cppcheck completed on the modified production
and native-helper units with no new significant diagnostic relative to their
baselines. The final helper enum correction was reanalyzed and retested. Its
source hash and full coverage are in
[the proof validation](../selection-restore-cpu/proof-validation.json).

Earlier **REVIEW** style, macro and explicitly initialized aggregate advisories
remain recorded in their original reports; this documentation does not
reclassify them. No additional confirmed defect was found in the
[integrated-source review](safety-review-2026-12-01.md). This final investigation
retains no C++ source change, so it requires no new C++ static-analysis pass.

Raw inventories, preparation records, initial blocked reasons, final follow-up
reports and hashes are retained in `measurements`. All full build, deployment,
VM and analysis evidence is preserved in verified development archives. The
single end-user changelog entry uses the final measured workload estimates:
about 10% less CPU in Icon view and 8% in Details view.
