# Responsive navigation preparation

This implements the contained navigation and admission work identified in the
[responsiveness audit](../responsiveness-audit/README.md). FileSpacer keeps its
native ExplorerBrowser view, spatial identity, native commands and associations.
This is a responsiveness change; it makes no claim of reduced CPU consumption or
faster native rendering. The cumulative performance changelog is unchanged.

## Implemented boundaries

- Parent menus prepare their ancestry, labels and copied absolute Shell
  identifiers in a separate STA. Icons, including overlays, arrive independently;
  a transparent bitmap reserves their column before the popup opens. Selecting
  an ancestor uses its prepared identifier instead of walking the hierarchy again.
- Quick Access discovery, pinned properties and destination names run outside the
  UI apartment. Copied namespace identifiers preserve contextual verbs; opening a
  destination uses the ordinary spatial publication path.
- Parent navigation, address submission, New Window, application/Shell opening
  requests, group recall and closed-window reopening prepare parsing, links,
  folder attributes and canonical identity away from existing window interaction.
  Direct command-line startup retains its original sequence in the new process,
  which has no existing file windows to unblock.
- A newer navigation supersedes older navigation from the same owner. Group
  members remain independent requests. Closing an owner or cancelling pending
  work invalidates its results. Cancelling a taken history entry returns it to
  closed-window history. The source closes only after spatial creation/activation;
  activating the source itself does not close it.
- Before publication, a prepared NTFS identity is checked again on the UI STA.
  A changed or unavailable binding cancels the result instead of assigning the
  former folder's state to a replacement at the same path. This final local
  identity lookup is deliberately synchronous; preparation is not a filesystem
  transaction and does not make all native publication calls nonblocking.
- An NTFS window ignores a delayed deletion when its current live identity still
  matches the window. It also rejects a former rename when the current identity
  still matches but the announced destination has another identity. Comparisons
  retain their Shell items and are invalidated before item-change callbacks can
  reenter. Existing real deletion and rename behavior is exercised separately.
- Optional network-share icon customization never waits for a permit or a busy
  per-entry cache. It returns the documented native default-icon result under
  contention. A custom icon can remain generic until the Shell requests it again
  or the view refreshes; a refusal does not cache a customization-read failure.

## Ownership and admission

Workers receive owned text and PIDLs, never a window's COM interfaces or C++
window object. They reconstruct Shell objects in their own apartment and release
those interfaces there. Admission remains held through COM cleanup; popup icon
states also retain their bitmaps until the popup has been destroyed.

All UI publication and callbacks run on the main STA. Receiver invalidation and
posting share a lock. Messages carry tokens instead of pointers. A separate
native event preserves opening completion delivery when posting fails; fallback
messages go through ordinary main-loop dispatch, after already queued messages.
The existing close-request filter and Shell thread-reference scope are retained.

Limits are per process: two parent preparations, two Quick Access preparations,
four popup icon states, four opening preparations with at most 256 pending/open
records, and four network-share customization reads. Cancelled in-flight work
retains its occupied preparation slot until its external call and COM cleanup
return. There is no thread per timeout or queue of workers waiting for an icon
permit. Cancellation does not interrupt an OS call already running.

## Qualification and reproducibility

Normal regression cases exercise real menus, native Shell views, exact target
folders, source selection/closure policy, address errors, links, history and
resource lifetime. `MenuIconTests.cpp` holds the actual icon-extraction boundary
while using the production helper and real GDI/Shell extraction after release.
The lifetime harness extracts the real main-loop code; only its completion
envelope is supplied by the harness. It does not substitute for application tests.
The durable stale-notification case delivers genuine former PIDLs through public
`SHChangeNotify`, then checks the native view, selection, SQLite row and saved
view settings. The existing deletion case still uses actual filesystem/Shell
deletions without announcing them itself.

The explicit probes in this directory stay outside default regression discovery:

- `01-GatedMenus.ps1` holds parent and Quick Access preparations on initialized
  STAs. Same-process, same-UI-thread windows must remain usable; independent lane
  admission, cancellation, owner closure and late-result rejection are checked.
- `03-GatedOpens.ps1` holds real prepared results before COM teardown/publication.
  It exercises four occupied slots, a queued fifth request, newer navigation,
  changed addresses, owner closure, returned reopening history and process exit.
  All opening-completion posts are deliberately rejected, requiring event delivery.
- `02-QuickAccessIdentity.ps1` compares canonical context verbs before/after a
  namespace PIDL round trip without invoking a verb or changing any pin.
- `04-ReplacedTarget.ps1` mutates a prepared target during held COM cleanup:
  rename/recreate and delete/recreate are distinct modes. It observes completion
  of the UI request through the application's own property, identifies a bound
  physical fixture by its contents and compares with an independent canonical
  opening. A cancelled former request is valid; duplicate or misidentified
  windows are not. Native rename delivery can briefly lag initial path metadata.

`GatedThread.h` is forced into a separate MSVC/NMAKE build only. No fault hook or
probe environment variable is read by the normal product. A gate watchdog is a
test failure, not a feature deadline. The probes gate our preparation/cleanup
boundaries; they are not a real stalled SMB server or arbitrary third-party DLL.

Use the normal Debug build procedure and the existing VM regression transport.
For the gated variant, use the current Debug `CXXFLAGS` from `Makefile`, append
`/FI <absolute-checkout>\tests\experiments\navigation-responsiveness\GatedThread.h`,
and select `OUTDIR=build\gated-navigation`. Check actual users of both output files
before rebuilding. `Run-GatedMenus.ps1 -Case Menus|Opens|Replaced|Deleted -VM AgentWin11` stages one
case through the existing runner, restores the normal EXE/DLL byte for byte and
removes the staging case in `finally`. Run it with the repository's CMD/MSVC
environment and no concurrent build or packaging operation in this checkout.

Validation receipts are preserved in [evidence](evidence/); the
[static analysis review](ANALYSIS.md) records coverage and diagnostic dispositions.
Archives retain original receipt bytes, with entry and archive SHA-256 hashes.
The final analysis index selects the latest coverage records; earlier executions
remain available instead of being overwritten.
Earlier failed attempts remain in the archives and local run directories; a failed launch or
test is never counted as a pass.

## Final qualification

| Check | Result | Receipt |
| --- | --- | --- |
| Windows 11 complete application regression | PASS, 120/120; host caller exit 0 | `full-final-win11` |
| Windows 10 final menu, lifetime, window and deletion cases | PASS, 14/14 | `core-final-win10` |
| Windows 10 final native Shell command cases | PASS, 4/4 | `shell-final-win10` |
| Blocked preparation, cancellation and target mutation, each OS | PASS, 4/4 per OS | `gated-*` |
| Quick Access namespace/verb identity | PASS, 6 pins on Windows 11 and 4 on Windows 10 | `namespace-identity-*` |
| Host snapshot replacement and preserved failure status | PASS | `runner-snapshot-final.log` |
| clang-tidy and Cppcheck | REVIEW, complete usable coverage | `ANALYSIS.md`, `analysis.zip` |

The complete replay has no failed, blocked or unexecuted case. Its host caller,
controller and guest all completed successfully.

The 14 and 4 Windows 10 counts are disjoint final-code selections, not a complete
Windows 10 suite. Earlier 36-case/119-case passages are retained as earlier code
qualification, not added to final counts. Completed final VM runs restore isolated
test state, leave production state unchanged and report no cleanup errors.

Normal and isolated gated Debug application builds completed with `/W4` and no
new warning. Full helper preparation retains three existing C4456 warnings in
unchanged ClosedHistoryTests/NativeSelectedLabelTests code. The normal final
incremental build is in the original full passage's caller log; the complete
isolated build and other final caller logs are in `host-build-and-launch-logs.zip`.

## Changed application files

| Area | Files |
| --- | --- |
| Navigation menus and invalidation | `ItemWindow.h/.cpp`, `FolderWindowMenus.cpp`, `FolderWindowInput.cpp`, `ShellMenuIcons.h` |
| Opening preparation and lifetime | `CreateItemWindow.h/.cpp`, `COMUtils.h`, `main.cpp` |
| Opening callers | `ClosedWindows.cpp`, `FolderGroups.cpp`, `ExecuteCommand.h/.cpp`, `FolderWindow.cpp` |
| Address input | `PathBar.h/.cpp` |
| Optional network-share icons | `MixedFolderProvider.cpp` |

The source-hash manifest also lists changed permanent tests and explicit probes.
`tests/client/Invoke-HyperVRunner.ps1` changes only the host exit-collection grace.
No installed protected controller script is changed.

## Remaining native boundaries

The queue prepares an opening; actual window/view creation, browsing and spatial
publication remain on the UI STA. The native view's default-command callback still
classifies its selection before handing folder opening to the queue. Copying an
identifier from an existing Shell object, live view/automation calls, persistence,
and application-owned Shell context-menu construction/submenu/invocation can still
enter synchronous native or extension code. A provider can also route calls back
to the UI or hold process-wide locks. These changes do not bound those calls.

Full Shell-menu session isolation needs separate qualification of view sites,
New/rename behavior, activation, recursive popups and asynchronous command
lifetime. Automatic-update network joins and Jump List lifetime are unchanged.
Ordinary title-icon and path-validation workers retain their prior admission
policy. The new limits describe the specific preparation and icon lanes above.
Neither a worker proxy to a live view nor abandoning a timeout is treated as
proof of isolation. No SMB preflight veto, file-operation replacement, private
view protocol or process-per-folder redesign is introduced.

## Runtime defects found during qualification

Holding COM cleanup exposed a real gap: a filesystem PIDL could bind a recreated
directory while publication still used the former NTFS identity. The independent
opening probe observed two windows for the new physical folder. The final
identity check cancels such prepared results before spatial lookup.

A separate delayed native deletion could close a freshly launched window for a
recreated directory and remove its current state. Positive NTFS identity checks
now reject disproven stale deletion/rename events. The permanent notification
case protects this behavior; true deletion and true rename remain covered by
their existing application cases.

Other failed attempts are retained as failures, including the initial 180-second
selection-matrix timeout (historical successful durations were 179–203 seconds),
the address harness writing before queued Ctrl+L had focused its editor, and the
initial mutation probes not yet distinguishing transient path metadata from
physical contents, or incorrectly requiring a deleted target to remain open.
The stronger probe subsequently confirmed the real identity defect above.
Direct reopening does not restore selection;
the notification test checks selection while open and actual persisted view
settings after reopening. These test expectations were corrected without changing
those product contracts. No failed attempt is counted as a pass.

One full 120-case execution passed in the guest but its host caller returned 1:
the task was still reported Running beyond the caller's 10-second exit grace
after the result file appeared. Subsequent inspection confirmed the matching completed
controller, Ready task state and actual task exit 0. This observation is recorded
separately and does not erase the original caller failure. The caller now allows
a bounded 60-second exit grace and still requires the actual task result. The
protected installation and per-case execution deadlines are unchanged.

The final complete replay uses a fresh run identifier and the existing standard
transport. Its 279 prepared files were verified byte for byte against the prior
package; the standard transport rewrites its run manifest. Application binaries,
helpers and case inputs are reused without recompilation. The modified host
caller is checked separately by the existing snapshot contract and live VM runs.

Public contracts checked include
[SHCreateThread](https://learn.microsoft.com/en-us/windows/win32/api/shlwapi/nf-shlwapi-shcreatethread),
[COM initialization](https://learn.microsoft.com/en-us/windows/win32/api/combaseapi/nf-combaseapi-coinitializeex),
[COM cleanup](https://learn.microsoft.com/en-us/windows/win32/api/combaseapi/nf-combaseapi-couninitialize),
[icon extraction](https://learn.microsoft.com/en-us/windows/win32/api/shlobj_core/nf-shlobj_core-iextracticonw-geticonlocation)
and [message waits](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-msgwaitformultipleobjectsex).
