# Review of the integrated performance changes

This review covers the production diff from `v1.6.1` to `37a7e175`: seven source
files, 348 added and 68 removed lines. It supplements the existing per-project
builds, native tests and static analyses; it does not replace them or reclassify
their historical verdicts. No further C++ change results from this review.

- **Unmoved Icon clicks:** the optimization accepts only the current hook's
  exact, unconsumed release, matching the native list, timestamp and finished
  gesture. A moved, cancelled, permanent-grid or unrecognized gesture keeps the
  conservative position-capture path. The ordinary save remains scheduled;
  actual drag completion still marks Icon positions dirty. Prediction setup is
  deferred until a drag needs it, with the existing native-drop fallback.
- **Position capture and merge:** the incomplete-capture identity set is skipped
  only when no previous partial snapshot needs merging. Canonical matching still
  goes through the folder comparator. The retained marker belongs to the same
  visible entry; PIDL allocations remain owned throughout moves into the result.
  Duplicate saved identities are removed before the marker is used. No new
  byte-order shortcut replaces canonical identity matching here.
- **Position application:** selected and unselected items retain separate native
  flags, including no-focus behavior. Paired point/identity arrays are built
  together before mutation, the prepared operation is consumed before reentry,
  and the redraw guard and per-item recovery remain. This preserves the
  selection-loss correction rather than measuring an incorrect faster layout.
- **Mixed-sort values:** a pointer is only a lookup hint; owned PIDL bytes must
  also agree. Retention is bounded by item count and payload, and restricted to
  scalar or owned string values. No COM call occurs while holding the cache
  mutex. Generation and active-state checks prevent insertion after invalidation
  or closure. Worker folders are apartment-registered; cached property values
  shared across apartments contain no retained COM interfaces. Expired weak
  references fall back to ordinary comparison. Enumeration, rename and native
  filesystem notifications retain invalidation paths.
- **Selection totals:** the new path accepts the typed native size property and
  falls back for unsupported values or enumeration failures. It publishes only
  an exact-count result. The owner, view generation and selection generation are
  checked after native calls, so a reentrant update cannot publish a stale or
  partial total. The original size representation and summation type remain.
- **Restoration indices and complete-set proof:** local identity records point
  into live owned snapshots, explicitly initialize every field, reject duplicate
  desired bytes and retain snapshot order for native actions. An alternative
  PIDL encoding keeps the Shell responsible for resolving identity. The new
  complete-set shortcut checks uniqueness, exact view identities and counts;
  partial or failed proofs keep the per-item path. Focus and scroll are handled
  independently. No persistent selection cache is added.

No additional confirmed defect was identified in these changes. The final
regression selection separately exercises state recovery, persistence, mouse
capture, cancellation, focus, view transitions and mixed-sort behavior on both
dedicated Windows versions. Its actual outcomes are recorded in the final
validation report, including any initial failures and their disposition.
