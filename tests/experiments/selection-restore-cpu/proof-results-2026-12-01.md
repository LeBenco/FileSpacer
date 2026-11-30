# Unchanged complete-selection proof

The retained change reuses the existing exact complete-set proof before checking
each selected PIDL individually. It applies only when at least 128 identities
are selected, selected and saved counts agree, and the total view count equals
the selection count. The proof checks opaque identity bytes, uniqueness and
counts again after enumeration. Partial sets, aliases, duplicates, failed native
queries and failed proofs retain the existing per-item path. Focus, scrolling,
cancellation and snapshot ownership retain their original handling.

The reference is `33c1f745`; production candidate `ShellViewSelection.cpp` SHA256
is `61DA175C3010D890C03C7A76F2EC713D714F7916CF08578369A00866C6489A0B`.
No replacement view, persistent cache, product instrumentation or private Shell
operation is introduced.

## Native function measurements

The final helper uses a typed scenario enum. Seven alternating pairs each run
32 restores in the real native Shell host. The values below are medians of
calling-thread user plus kernel CPU, in milliseconds per 32 restores. These are
**procedure measurements, not FileSpacer application workload gains**.

| System | View | Reference | Candidate | CPU reduction | Cycle reduction |
|---|---|---:|---:|---:|---:|
| Windows 11 | Icons | 750 | 78.125 | 89.6% | 87.3% |
| Windows 11 | Details | 750 | 109.375 | 85.4% | 81.7% |
| Windows 10 | Icons | 812.5 | 109.375 | 86.5% | 86.9% |
| Windows 10 | Details | 812.5 | 125 | 84.6% | 85.0% |

Unchanged partial-selection controls show no consistent regression: Windows 11
Icons has identical procedure CPU medians and 1.4% more cycles; Details has 9.1%
less procedure CPU and 4.2% fewer cycles. The unchanged code path is not claimed
as an improvement. Changed-selection controls retain exact membership, focus,
duplicate fallback and cancellation. Their block CPU medians are identical
except Details replace-one (+3.0%); cycle changes vary in both directions. No
gain is claimed for these controls. Coarse CPU accounting and ordinary variation
remain visible in the raw data.

The first prototype ran the complete-set matcher for partial sets too. Its
partial-selection CPU medians increased by 4%/15%, without a corresponding
cycle or block CPU increase. The final implementation first checks the total
view count, avoiding that needless matcher work. Both initial measurements and
final reruns are preserved, rather than replacing the initial results.

## Complete FileSpacer workload

Four Release runs alternate reference/candidate/candidate/reference. Each
performs eight Icon preview/cancellation rounds with all 5,000 items selected,
after one warm-up outside the counters. All four pass exact identity, focus and
normal-exit checks. Whole-application CPU medians are 66,023.4375 versus
64,117.1875 ms: nominally **2.9% less CPU**, with 3.2% fewer process cycles.
The two observations per arm overlap; this modest result is not a general
application speedup or a reliable per-view cumulative percentage. It is not
added to the native function percentage.

The attempted cumulative comparison against the actual 1.6.1 executable fails
its correctness control: the old version retains only 4,942 of 5,000 selected
items after returning to medium Icons. Six additional observations over five
seconds remain at 4,942. The failure is preserved and excluded from performance
claims. This is consistent with the previously diagnosed native positioning
selection loss corrected in `47c41ad2`; current main and this candidate pass the
same complete-selection workload. No assertion or old binary was altered to
make this comparison pass.

## Validation and evidence

Debug and Release MSVC/NMAKE builds pass without new `/W4` warnings. The targeted
Debug native persistence case passes on Windows 11. Final native comparisons
pass complete selections on Windows 10 and 11, and unchanged partial and changed
selections on Windows 11. These are actual Shell checks, not simulated providers;
they do not constitute a full regression-suite run.

Static analysis: **PASS for this change**. clang-tidy and Cppcheck complete for
the modified production and native-helper units with real x64 MSVC/ATL/SDK
headers for clang-tidy and official Cppcheck models. Diagnostic messages match
their corresponding unchanged baselines. An initial helper parameter warning
was corrected using a distinct scenario enum, then both analyses and native
checks were rerun. Existing aggregate-initialization advisories and style
warnings remain unchanged; no new significant diagnostic remains. Historical
analysis verdicts for previous developments are not changed by this verdict.

`measurements/proof-*` preserves raw data and summaries, including source and
raw-file hashes. `proof-validation.json` records run identities and coverage.
Full build, VM and analysis logs remain with the development build evidence and
are preserved in its verified archive when the worktree is removed. Final
user-facing cumulative changelog figures are deferred until optimization ends.
