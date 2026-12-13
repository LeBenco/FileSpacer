# Performance experiments based on Arke

13 December 2026. FileSpacer reference `a8369ad3`, candidate `07e22774`, x64 Release,
MSVC 14.44, Windows 11 guest, fr-FR. The comparison targets the techniques in
[Arke v0.12.1](https://github.com/Koimsurai/Arke/tree/v0.12.1).
Search and indexing were outside this investigation. These measurements
compare FileSpacer builds or small native probes. They do not measure Arke.

## Change retained in ItemWindow.cpp

When WM_GETICON times out while building the title menu, skip further
requests to that UI thread for the current popup. Use the existing stock
folder icon for that window and the remaining windows on that thread.
The next popup starts afresh. A missing icon, a different error or a different UI thread
does not suppress a request. Separate busy threads can each cost 100 ms.

The real application ran with six visible test windows on a foreign UI
thread and one responsive window on another thread in that same process.
The test double held WM_GETICON until the menu closed. A physical click in
the guest opened the menu. The driver timed the interval from click helper
entry to discovery of the popup window, then verified the command IDs,
the independent responder, Escape, and six requests on responsive rounds.
The interval includes input and polling overhead and ends before any
paint-completion check. The busy peer was simulated.

Each process ran 30 openings, 15 responsive and 15 blocked in interleaved
order. A is the reference and B the candidate. Host utilization was sampled
every two seconds using GetSystemTimes. CPU is GetProcessTimes user plus
kernel for FileSpacer, across all its threads. Cycles are QueryProcessCycleTime
for the same process. Totals include dismissal and activity between clicks.
The CPU clock advanced in 15.625 ms steps, so individual CPU samples often
read zero. No conversion from cycles to seconds was used.

| Run | Host busy range | Responsive median ms | Blocked median ms | Total CPU ms | Million cycles |
| --- | ---: | ---: | ---: | ---: | ---: |
| A1 | 44–68% | 80.16 | 720.32 | 453.125 | 1,623.1 |
| B1 | 41–50% | 80.50 | 159.73 | 281.250 | 1,462.6 |
| B2 | 43–71% | 80.09 | 159.60 | 328.125 | 1,522.8 |
| A2 | 41–58% | 80.03 | 720.80 | 375.000 | 1,579.5 |

Across the two runs per build, the blocked samples span 697–737 ms for A
and 142–176 ms for B. Medians are 720.5 and 159.6 ms. Responsive medians
are 80.1 and 80.3 ms. An earlier 40-opening ABBA trial gave 721.4 and
158.9 ms blocked. The effect survives order reversal and overlapping host
loads. Both total counters fall in each pair, but total CPU falls by 26%
and cycles by 6.8%. Longer waits also allow unrelated background work.
The reliable conclusion concerns the repeated waits in this specific menu.

Release executable SHA-256 values were checked in the guest.

- A `47BEA7228A6EC1A1ECBB07DA4C4243DB601BAD8A26C6D3339D7F6397F8A8DF9D`
- B `9813E3FAB810E67A8792819D0ADD877AA2A07A8E1A81B55A9FCB78A54A76FBD4`

## Other experiments

### Menu isolation and asynchronous icon delivery

[Arke's menu process](https://github.com/Koimsurai/Arke/blob/v0.12.1/crates/app/src/shell_host.rs)
motivated an isolation trial. Two FileSpacer menu STAs were held inside
a gated Shell handler. A separate FileSpacer process reached a usable
folder in 687 ms and opened two native menus in 199 and 61 ms while both
original handlers remained held. This demonstrates isolation. One run
with a full second application cannot establish a prewarmed helper's CPU
cost or validate proxying extension calls, owner windows, Properties,
clipboard objects and asynchronous handlers. Keep the existing
[menu lifetime rules](../shell-menu-responsiveness/DELIVERY.md).

A second prototype limited the icon worker to one outstanding UI post.
For 96 real Desktop PIDL extractions per popup, all 96 bitmaps reached the
right commands. With immediate pumping both variants posted 96 messages.
With 10 ms pumping the count dropped from 96 to 2, with median CPU of
31.25 ms for each. Holding dispatch through extraction reduced posts
to one but gave no consistent cycle saving. Four runs per arm and mode,
including a cold first pass. Do not infer a speedup from message count.

### Directory and file operations

Native procedure probes used fresh guest fixtures. Each row gives the
median per operation over eight blocks per arm in balanced ABBA / BAAB
order, except recycling with four blocks. Each sort block ran 12 times,
each listing block 24 times. Results include all samples. Host utilization
during this pass ranged from about 52% to 76%. Process counters exclude
work in other processes, including Shell servers. The local virtual disk
does not predict network or physical SSD throughput.

| Workload | A / B | CPU ms A / B | Million cycles A / B | Elapsed ms A / B |
| --- | --- | ---: | ---: | ---: |
| Sort 12,070 strings | Property values / NLS keys including generation | 63.80 / 9.12 | 254.86 / 36.53 | 64.25 / 9.21 |
| List 8,192 files | Basic / large fetch | 5.53 / 7.49 | 22.39 / 29.67 | 5.63 / 7.46 |
| List and sort | Full / also sort a first page | 7.49 / 7.49 | 31.90 / 30.67 | 8.04 / 7.70 |
| Copy 96 files | Shell / four CopyFile2 workers | 468.75 / 54.69 | 1,807.51 / 272.39 | 513.66 / 67.11 |
| Move 96 files | Shell / serial MoveFileExW | 335.94 / 31.25 | 1,340.18 / 138.27 | 371.09 / 41.68 |
| Remove one 512-file directory | Recycle / private staging | 265.63 / below resolution | 923.73 / 4.86 | 203.72 / 1.23 |

- [Sort keys](https://github.com/Koimsurai/Arke/blob/v0.12.1/crates/core/src/collate.rs#L75)
  improved CPU and cycles in all eight pairs. The 2,415 comparisons among
  70 sample names agreed. Ordering strings of the form `x<character>12`
  for nonzero, nonsurrogate BMP code units exposed 75 discrepancies
  among 63,486 adjacent pairs. For real files `x\uFE7C12.txt` and
  `x 12.txt`, the Shell's ItemNameDisplay values compared positive with
  [PVCF_DEFAULT](https://learn.microsoft.com/en-us/windows/win32/api/propvarutil/ne-propvarutil-propvar_compare_flags)
  and negative with LCMapStringEx user-default sort keys using ignore-case
  and numeric digits. Preserve [mixed sorting](../mixed-sort-cpu/results-2026-11-29.md).
  Even a rare difference matters when a comparison can fall back to the
  native order after a cache miss.
- [FindFirstFileExW](https://github.com/Koimsurai/Arke/blob/v0.12.1/crates/core/src/winfs.rs)
  returned matching names, sizes, write times and attributes. Large fetch
  used more CPU and cycles in all eight pairs. One 24-list block averaged
  66.35 ms elapsed per list with 8.46 ms CPU and 31.98 million cycles.
  The first 128 entries also arrived later with large fetch.
- [Progressive listing](https://github.com/Koimsurai/Arke/blob/v0.12.1/crates/core/src/service.rs)
  produced a sorted 128-entry snapshot in 1.92 ms with large fetch.
  Full-result CPU was tied. A held generation released after a deletion
  and insertion left the refreshed result intact. The saved listing was
  stale until refreshed. This was a local worker simulation. No fresh
  SMB measurement, independent virtual list or second file cache was added.
  FileSpacer delegates publication to the native view. The existing
  [navigation preparation](../navigation-responsiveness/README.md) and
  cancellation path remain in place. Earlier tests of the reference code
  closed an in-flight 60,000-entry ZIP six ways and reopened it. Two older
  remote ZIP tests also observed Shell cancellation. These results concern
  closing a pending view only.
- [Notification batching](https://github.com/Koimsurai/Arke/blob/v0.12.1/crates/core/src/service/watch_hub.rs)
  was tried with separate directory handles for basic and extended reads.
  Each of four create/write/rename bursts produced 256 notifications and
  64 verified final files. Extended events carried all 64 final sizes.
  These were local filesystem operations on a private directory. Reducing the
  event stream to final names loses transitions needed for spatial identity.
  Keep the native view's notifications and [immediate state checks](../notification-inspection-cpu/README.md).
- [Copy](https://github.com/Koimsurai/Arke/blob/v0.12.1/crates/platform/src/windows/fast_copy.rs)
  and [move](https://github.com/Koimsurai/Arke/blob/v0.12.1/crates/platform/src/windows/fast_move.rs)
  used 4 KiB files on one local volume. The reference queued each
  source through IFileOperation with UI disabled and performed the batch
  once. Timing included Shell item creation.
  The direct variant used known
  paths. All contents and one alternate stream survived.
  Both direct calls refused an existing target. A pre-cancelled copy
  left no target. This does not cover undo, merge, prompts, mid-operation
  cancellation, cloud placeholders, virtual folders or cross-volume moves.
  FileSpacer delegates regular file commands to the Shell. These timings
  do not justify intercepting those commands.
- [Fast recycling](https://github.com/Koimsurai/Arke/blob/v0.12.1/crates/platform/src/windows/fast_recycle.rs)
  was approximated by a private rename plus a path record. Only the Shell
  wrote the actual Recycle Bin. Recovery was outside the measured interval.
  Four real recycled directories were recovered through Shell automation
  and four staged directories were renamed back. All 512 contents were
  verified each time. The private operation provides no Shell undo or
  recovery contract. Reject direct writes to the Recycle Bin.

### Thumbnails

[Visible priority](https://github.com/Koimsurai/Arke/blob/v0.12.1/crates/core/src/loader.rs)
and [caching](https://github.com/Koimsurai/Arke/blob/v0.12.1/crates/core/src/thumb_cache.rs)
were tested through IShellItemImageFactory with eight fresh sets of 48
BMPs. Requesting the last eight first brought their median availability
from 502 to 174 ms. Full-set median CPU was 242 vs 234 ms and cycles
971 vs 966 million. The Windows cache returned 384/384 matching sampled
pixels, taking a median 55 ms CPU per set. A changed image missed the
cache in all eight trials. This tests scheduling and the existing cache.
FileSpacer has no ownership of thumbnail scheduling inside ExplorerBrowser.
No duplicate memory or disk cache was retained.

## Validation and limits

Debug and Release built with MSVC/NMAKE and /W4. The only production
change is in ItemWindow.cpp. Clang-tidy and Cppcheck produced the same
diagnostics on the original and changed translation units, with the
same x64 Debug options, C++14, Windows SDK 10.0.19041.0 and MSVC/ATL
14.44.35207.

The driver for the first icon trial blocked on its own simulated windows
while scanning titles. The final driver found the popup by class without
reading titles. The directory probe initially reused one notification
handle across two record formats and crashed. Separate handles and
record length checks resolved that failure. An initial recycle lookup
failed to rediscover the test item. Recovery via Shell automation verified
the exact source directory, generated name and all file contents, including
the earlier fixtures. Only complete passes contribute to the tables.

In Debug, both existing title-menu cases and the timed-out peer check
passed on Windows 11 and 11 Pro after clearing the guest desktop. Foreign
windows initially covered the confirmation button. Windows 10 passed
customization and the peer check. Its standard Actions case still found a
foreign dialog over the button. A separate copy of the scenario with an
initial physical click on FileSpacer's caption passed all the same action
assertions. The first copy had lost its UTF-8 BOM, preventing Windows
PowerShell from recognizing the French lock label. The successful copy
used the original encoding. No regression case or performance threshold
was added. These were targeted checks only.

## Follow-up on demand-driven menu work

[Arke's deferred Windows submenus](https://github.com/Koimsurai/Arke/blob/v0.13.0-rc.2/crates/app/src/explorer/menu/lazy.rs)
suggested checking what FileSpacer prepares for commands that cannot be
used. FileSpacer already forwards native submenu initialization. Its own
title menu, however, resolved every Shell ancestor even when Close Parents
was excluded from the composition or had no other window to close.

The follow-up skips that walk in both cases. The default item remains
disabled when the folder is alone. When the command can apply, the menu
still checks the actual window properties and execution resolves the
current ancestors again. No cached identity, new notification or delay
is involved.

The reference for this experiment includes the WM_GETICON change above
(`831fdb32`). The Release candidate (`61f995af`) executable had SHA-256
`AFF8319984807BB566B2F88C89B31064E450E74B3228A7CB7BEA7CF63CCF99A3`.
The guest checked the executable hash and the same menu IDs and enabled
states on each pass. The local fixture had 50 nested directories between
a parent and a leaf. Each block used two warm-ups and 16 measured clicks
and dismissals. A1, B1, B2, A2 ran in that order. Each cell gives total
FileSpacer process CPU in ms and millions of process cycles.

| Case | A1 | B1 | B2 | A2 |
| --- | ---: | ---: | ---: | ---: |
| Default, leaf alone | 234.375 / 1165 | 125 / 561 | 125 / 617 | 312.5 / 1071 |
| Command hidden, ancestor open | 187.5 / 1089 | 78.125 / 578 | 140.625 / 565 | 250 / 1033 |
| Command enabled, ancestor open | 296.875 / 1182 | 265.625 / 1220 | 328.125 / 1125 | 312.5 / 1230 |

For 32 measured openings per build and case, the first two cases saved
54% and 50% CPU and 47% and 46% cycles. In the enabled control the two
totals changed by less than 3%. After each control block the driver sent
the actual command and verified that the ancestor closed and the leaf
remained open. Per-block median click-to-popup readings stayed around
80 ms, including input and polling. No visible speedup is established by
this test. The deep fixture amplifies the cost of the walk.

The final Debug build passed the deep-folder probe in both Windows 10
and 11 guests. Both permanent title-menu cases also passed on Windows
11. The Windows 10 run covered the deep-folder probe only. No new /W4,
clang-tidy or Cppcheck diagnostics were found in the changed unit.

The newer [network transfers](https://github.com/Koimsurai/Arke/releases/tag/v0.13.0-rc.2),
cloud thumbnails and permanent deletion paths still concern operations
handled by the Shell here. FileSpacer has no corresponding application-owned
swap chain to resize, recursive folder-size scan or resident file index.
