# Responsiveness boundary audit, 1 December 2026

## Result and scope

FileSpacer has several synchronous external calls on its main UI apartment,
including calls made before its own menus become visible. It also has existing
protections which must not be discarded: asynchronous path validation, menu icon
loading, native asynchronous enumeration, provisional SQLite recovery, stale-view
guards, and separate processes for Folder Options and PowerToys Peek.

The audit recommends starting with the application-owned navigation menus, then
the preparation of folder opens, while qualifying native context-menu isolation
separately. Worker saturation and process shutdown are separate workstreams from
UI responsiveness. A blanket conversion to a common worker queue would move some
problems rather than contain them.

This is an audit, not a product change or a claim that every possible hang has
been reproduced. Source baseline: FileSpacer `88c0f85e`. Inspiration inspected:
RustyFiles `3b44af51f8b44d3370e1829b3bc66b5f4e79f8a4`. The RustyFiles sources were
read, not built or run. Only two existing SQLite fault-injection cases were
executed for this audit. No application source, permanent test, or changelog was
changed.

## Method and evidence levels

The starting point is the dependency graph, not timings on a particular PC.
Searches cover waits, synchronous window messages, filesystem access, Shell COM
calls, network calls, database locks, worker admission and process lifetime.
Callers and existing protections are then inspected; an API name alone is not a
finding. Same-thread toolbar messages, event-driven waits in a helper process,
and a normal modal dialog are not classified as UI hangs by themselves.

- **Source finding:** the identified call/queue/lifetime relationship exists in
  this revision. A dependency that stalls there has the described conditional
  effect. This does not establish real-world incidence or measured delay.
- **Executed:** a named current test actually ran; the report states exactly what
  it asserts and what it leaves untested.
- **Qualification pending:** a proposed controlled fault has not been injected
  into that production boundary. No PASS or reproduced defect is assigned.

Priority reflects potential impact, ownership of the path, existing containment
and implementation cost, not a measured frequency ranking. The table covers the
relevant source paths; it is not formal verification of all Windows or third-party
code. The unchanged product's static analysis was not rerun for this documentary
audit.

## Boundary inventory

All rows below are source findings. Only R08 has new executed fault-injection
evidence. Source links refer to the audited FileSpacer revision through the
repository-relative files and function names; line numbers are recorded where
they help locate the finding.

| ID | Boundary and entry points | Existing protection and remaining exposure | Priority / cost | Controlled qualification still needed |
| --- | --- | --- | --- | --- |
| R01 | Folder opening, reopen, group recall and address submission: `CreateItemWindow.cpp` (`itemFromPath`, `resolveLink`, `openFolderWindow`, line 155); `ExecuteCommand.cpp::openItem`; `ClosedWindows.cpp::reopenLastWindow`; `FolderGroups.cpp::openFolderGroupsDialog`; `FolderIdentity.cpp::getFolderIdentity` (123); `PathBar.cpp::setItem` (79). | Parsing, attributes, link resolution, local identity I/O and ancestor metadata can run on the UI STA. The folder-open mutex is a separate, bounded 10 s COM-aware wait; it does not bound the preceding identity calls or subsequent provider calls. Remote identity deliberately uses a path instead of opening a remote NTFS handle. | High potential impact / medium-high. Preserve one window per identity, canonical names, source-window lifetime and exact error semantics. | Gate parsing/attributes/identity separately; stall one group member; close or supersede the request before release; verify no duplicate publication, stale open or lost history. |
| R02 | Parent navigation menu: `ItemWindow.cpp::openParentMenu` (2494). Related ancestry work: `getParentWindowProperties` (2722). | Parent enumeration, names and `SHGetFileInfo` with overlays are synchronous before the popup. Existing asynchronous `ShellMenuIcons` is used elsewhere, not here. Ancestry identity work is also synchronous. The menu's keep-alive and operational checks protect lifetime, not response time. | Best contained first candidate / low-medium for icons; higher for independent ancestry preparation. | Gate the icon/overlay stage, then parent/name resolution separately. Show usable commands before optional icons; close the owner before completion; preserve parent identities and native icons when they arrive. |
| R03 | Quick Access destination discovery: `FolderWindowMenus.cpp::openQuickAccessMenu` (221), `ClosedWindows.cpp::enumerateQuickAccessFolders` (109). | Icons are already asynchronous. Namespace parsing, `BindToHandler`, enumeration, folder attributes, pinned properties and names still finish on the UI before the menu opens. Moving only icons does not contain this stage. | High potential impact / medium. Preserve namespace identity and its contextual verbs; do not silently substitute filesystem destinations. | Gate enumeration and a single pinned property independently; verify other same-process windows and cancellation; return a late success/error after the popup or owner has gone. |
| R04 | Application-created Shell menus: `FolderWindowMenus.cpp::queryBackgroundMenu` (91), `trackContextMenu` (141), `trackQuickAccessContextMenu`; `ItemWindow.cpp::openProxyContextMenu` (3045); `FolderWindowViewMenu.cpp`. | `GetItemObject`, binding, `QueryContextMenu`, submenu callbacks and invocation can execute extensions on the UI. Reentrancy/lifetime guards and Shell thread references are already present. They do not impose a deadline. The content view's own context menu is a different ownership boundary. | High potential impact / high. Independently constructed menu sessions are more plausible than moving a live view's menu interface. | Controlled real Shell handler blocked during construction, submenu initialization and invocation, one phase at a time; close/rename/New and command routing must remain correct. Qualify application menus and native content menus separately. |
| R05 | Native browse/refresh, filtering, presentation and view callbacks: `FolderWindow.cpp::browseToItem` (782), `refreshView` (796), `GetViewFlags` (1769); `ShellViewHost.cpp::navigate` (282); `ShellViewFilter.cpp::ShouldShow` (53); `MixedFolderProvider.cpp::CompareIDs` and property delegation; view-state modules. | Enumeration requests async operation; filter is free-threaded; view generations and deferred-close guards exist. Initial binding, refresh, a property handler, filter name/attribute lookup or a synchronous native view call can still wait. `CDB2GVF_NOINCLUDEITEM` is intentionally absent for the current filtering path: toggling it is not a justified fix. Posted notifications are not a guarantee of bounded UI work under a flood. | High impact boundary / high or architectural. Keep the native view and qualify specific paths before redesign. | A controlled namespace/property provider, distinguishing slow enumeration from blocked initial binding, refresh and filter callbacks. Inject notification bursts; verify selection, spatial state and closure. Record the actual executing thread rather than assuming it. |
| R06 | Validation and ordinary icon jobs: `ItemWindow.cpp::validateItem` (2324), `validateItemPath`, `resolveItem` (2394), `IconThread::run`; `COMUtils.cpp::StoppableThread`; `SearchBox.cpp::IconState`. | Filesystem validation is asynchronous and only one check is current per window. Tokens reject obsolete results. Icon stop is cooperative, without joining the UI to the worker. Virtual items, explicit refresh validation and submission-failure fallback retain synchronous resolution. Invalidating a request does not interrupt an OS call already in flight; multiple windows or repeated replacements can retain outstanding work. | Medium / medium; include in opening and worker-lifetime work. | Block an actual validation/icon call, replace its target or close the window, then release it; measure outstanding jobs and resources. Also exercise the synchronous virtual/fallback paths. Existing local moved-target tests do not inject a hung provider. |
| R07 | Network-share custom icons: `MixedFolderProvider.cpp::ShareIconReadSlot` (441), `ShareIconLocation::load`, `ShareIconExtractor`. | Owner-thread calls avoid customization I/O; extraction is deferred with the native async contract. Four slots cap active reads. A worker waits indefinitely for a slot, and a slot holder can wait on remote I/O. Four stalled holders prevent later customization reads in this process from progressing; waiting callers are not bounded by the semaphore. | Medium / medium-high. Background starvation is not by itself a demonstrated UI freeze. | Hold all four reads at a controlled gate, request an icon from another server and exercise the UI. Count holders, queued callers and abandoned generations; release gates and verify recovery. Do not equate concurrency limiting with cancellation. |
| R08 | SQLite initialization, reads, writes and close: `FolderStateStore.cpp::Lock` (280), `folderStateStore` (1408), write methods; `ItemWindow.cpp::loadFolderState` (637), `persistViewState` (764); `FolderWindow.cpp::StorageWaitThread` and retry; `FolderWindowProvisional.cpp`. | Ready WAL reads avoid the application write mutex. Writes share a nominal 3 s mutex/SQLite busy budget. Initialization can use a non-waiting retry and provisional UI; failed initialization is retried and state is preserved. Ordinary writes and first initialization can still wait on the UI. The lock budget is not a hard deadline on disk I/O or on an entire multi-call UI command. | Medium / high for a general write queue because ordering, close and durability matter. Preserve existing recovery first. | New evidence below covers raw-store locking and actual provisional recovery. Still measure ready-connection UI save/close under a held lock, multiple affected windows, repeated operations and stalled filesystem I/O. Do not call all persistence asynchronous. |
| R09 | Explorer automation on open/navigation/close: `ItemWindow.cpp::registerShellWindow` (2132), `onViewReady`, `unregisterShellWindow` (2148); `main.cpp::CloseRequestFilter`. | `IShellWindows` calls are synchronous on the UI. The filter preserves close requests that COM would otherwise consume, but dispatches them after the pending call. It does not release a hung call or make the remaining windows independently usable. | High potential impact / high. Preserve Shell discovery and lifecycle; do not use a worker proxy that simply calls back to the blocked UI. | Controlled out-of-process COM delay; close multiple windows of the same UI STA during the delay; verify delivery after release and no stale view cleanup. Separate COM-pumped restricted responsiveness from ordinary message dispatch. |
| R10 | Work outliving windows: `ClosedWindows.cpp::refreshReopenJumpLists` (540), `updateReopenJumpLists` (423); `main.cpp` (546); `Update.cpp::waitForUpdateThread` (55); `UpdateInstaller.cpp` jobs. | Jump List triggers are coalesced and the cross-process update mutex wait is bounded to 10 s. The holder's Shell validation/icon extraction is not bounded by that mutex timeout. A refresh holds a process reference. Startup helper threads and the automatic update worker are joined without a finite join deadline at shutdown; update cancellation is checked between synchronous calls. | Medium / medium-high. A process remaining after its windows close differs from UI freezing. | Hold Shell work while closing the last window; separately delay DNS/proxy/connect/read for updates. Check process lifetime and normal completion after release. Avoid dropping live COM apartments or terminating in-process threads to force exit. |
| R11 | File commands: `ItemWindow.cpp::proxyRename` (3111), `ShellUtils.cpp::invokeDefaultVerb`, `CreateItemWindow.cpp::resolveLink`, `main.cpp::invokeShellCommand`, native drag/drop. | Native `IFileOperation`, Shell invocation and existing thread references preserve associations and undo. `CMIC_MASK_ASYNCOK` permits asynchronous invocation, not a guaranteed bound on arbitrary handlers. `SEE_MASK_NOASYNC` waits for invocation, not for the launched application to exit. Some native calls pump restricted/modal messages. | High potential impact / high. Do not replace native copy/undo/drag as an incidental responsiveness fix. | Block rename/invocation at a real provider boundary; assess other same-process windows, cancellation, target identities and source notification restoration. Keep modal interaction distinct from a hung API. |
| R12 | Optional applications: `FolderWindow.cpp::selectSearchSuggestion` (610); `Everything.cpp`; `FolderWindowInput.cpp` (250); `Peek.cpp`. | Everything's icon is loaded asynchronously; explicit executable discovery and process creation can still wait. Peek decoding/rendering is already in a different program; its enablement/configuration/version discovery and selected paths are read on our UI. Neither launch path waits for the child's lifetime. | Lower first priority / low-medium for independent discovery; not a new preview engine. | Slow executable/configuration access, disconnected custom Everything path and failed launch. A hung launched Peek should not be confused with its synchronous preparation. Verify original filter/text on Everything launch failure. |
| R13 | Other-process window snapshots and ancillary helpers: `ItemWindow.cpp::captionWindowBitmap` (2681) and caption-menu loop (2890); `WindowPlacement.cpp`; `UpdateInstaller.cpp::requestQuit`; `FolderOptionsDialog.cpp`. | Caption icon requests have a 100 ms timeout per foreign window, but no whole-menu budget; many slow recipients can add delay. Placement uses window metadata rather than unbounded application message round trips. Update shutdown coordination has explicit message/process budgets in its helper. Folder Options runs in a separate invocation, so its event-driven infinite wait is not a hang of the main file-manager UI. | Medium for caption-menu scaling / low-medium; retain existing helper isolation. | Several distinct nonresponsive counterpart processes, measuring the whole popup and cancellation. Do not infer a 100 ms whole-command bound from one request, or treat every `INFINITE` occurrence as a defect. |

## What is useful in RustyFiles, and what is not a guarantee

Links are pinned to the inspected revision rather than a moving branch.

1. [Menu staging](https://github.com/gelenmedya/rustyfiles/blob/3b44af51f8b44d3370e1829b3bc66b5f4e79f8a4/crates/rf-app/src/ctx_menu.rs#L72):
   application commands are presented before asynchronously collected Shell
   commands. This motivates R02-R04, not a requirement to replace FileSpacer's
   native menu appearance or Shell view.
2. [Dedicated STA threads](https://github.com/gelenmedya/rustyfiles/blob/3b44af51f8b44d3370e1829b3bc66b5f4e79f8a4/crates/rf-win/src/sta.rs#L112):
   menus, outgoing drags and previews have separate lanes. The comments describe
   interference between them and cross-thread window activation. This is evidence
   to check dependency chains, not proof that one extra thread prevents every
   freeze. The shared Shell `VecDeque` has no admission bound in this file.
3. [Timed calls](https://github.com/gelenmedya/rustyfiles/blob/3b44af51f8b44d3370e1829b3bc66b5f4e79f8a4/crates/rf-win/src/sta.rs#L146):
   `call` gives up waiting for its answer; the queued/running job remains. A
   permanently stuck job can still stop later work on that STA. Applying a timeout
   must include accounting for the abandoned work and cannot justify killing its
   thread.
4. [Thumbnail lanes and backlog policy](https://github.com/gelenmedya/rustyfiles/blob/3b44af51f8b44d3370e1829b3bc66b5f4e79f8a4/crates/rf-win/src/thumbs.rs#L381):
   urgent requests have two workers and retain only two waiting requests; ordinary
   image requests prefer newest work and discard old backlog. That gives R06/R07
   useful admission/cancellation ideas. Both urgent workers can still stall, and
   the wake channel is unbounded; this is not a proof of globally bounded memory
   or universal progress. CPU/I/O background priority changes scheduling, not the
   amount of work required.
5. [Load cancellation, generations and watch setup](https://github.com/gelenmedya/rustyfiles/blob/3b44af51f8b44d3370e1829b3bc66b5f4e79f8a4/crates/rf-app/src/folder_view.rs#L1856):
   directory access is moved away from UI, cancelled loads are made obsolete,
   and batches are combined before UI updates. FileSpacer already has view
   generation guards. RustyFiles' streaming listing is its own view model and
   cannot simply replace ExplorerBrowser enumeration while preserving our native
   view. Checking cancellation between batches does not interrupt a blocked OS
   enumeration call.
6. [Network preflight](https://github.com/gelenmedya/rustyfiles/blob/3b44af51f8b44d3370e1829b3bc66b5f4e79f8a4/crates/rf-win/src/netprobe.rs):
   a nominal two-second name/SMB-port check and short negative cache avoid some
   long SMB waits. Its comments document WinFsp/cloud-drive regressions and the
   SMB-over-QUIC false-negative case. Do not use this as an authoritative access
   or deletion test in FileSpacer. An advisory status probe, if ever justified,
   must not veto an otherwise valid Shell provider.
7. [DirectLook's separate process](https://github.com/gelenmedya/rustyfiles/blob/3b44af51f8b44d3370e1829b3bc66b5f4e79f8a4/crates/rf-app/src/look/app.rs):
   process boundaries can contain some failures. FileSpacer already delegates
   actual previews to PowerToys Peek and runs Folder Options separately. Adding a
   new preview engine is not an identified responsiveness need.

RustyFiles therefore helps expose likely boundaries, but neither its marketing
claim nor a Rust implementation proves that all work is cancellable, that a
queue cannot stall, or that its policy is compatible with every Windows provider.

## Controlled qualification protocol

No new permanent test or general fault-injection framework is proposed by this
audit. Use the existing VM transport and fixtures, with a small disposable probe
for each boundary when that boundary becomes an implementation workstream.

1. Publish an **entered** signal at the real dependency boundary, then hold it on
   an explicit **release** gate. Release is unconditional in cleanup. A bounded
   watchdog ends the diagnostic as failed/incomplete, never as success. Sleeping
   for an arbitrary duration or using an unreachable IP alone is insufficient to
   establish which call was actually blocked.
2. For UI effects, establish two folder windows on the **same PID and UI thread**;
   verify those identities explicitly. A responsive window in another process
   does not establish same-process responsiveness. Test meaningful interaction
   and closure in addition to a bounded message probe. Modal menu/COM dispatch
   can answer a probe without accepting ordinary input.
3. Test three outcomes where relevant: delayed success, delayed error, and no
   completion during the observation period. Also close or supersede the target
   before releasing its result. Check selection/focus, canonical folder identity,
   one-window publication, persisted positions/history and cleanup.
4. For worker containment, occupy **every available slot**, then request work
   against an unrelated healthy target. Record pending and running jobs, resources
   and process exit after windows close. A one-slow-job case does not prove that
   a pool has enough capacity under saturation.
5. Use a real Shell test provider/handler for COM ownership and callback behavior;
   internal fakes can validate local state handling but do not validate native
   ExplorerBrowser, overlays, provider apartments or cross-thread window effects.
   Real SMB/redirector trials complement the controlled fixture; DNS cache,
   firewall, credentials and OS timeouts otherwise make network-only failures
   ambiguous. Qualify WSL/cloud/virtual providers separately where affected.
6. Measure command-to-response/close latency and time spent unable to dispatch
   relevant work, including long-tail observations. These elapsed-time measures
   are appropriate for responsiveness; record CPU separately and make no CPU
   saving claim from them. Per-call timeouts must not be reported as whole-command
   deadlines. Prove an actual blocked boundary before attributing elapsed delay
   to it; unrelated OS load remains a source of measurement variation.

## Executed evidence

Run `152493c758bf44adb3ca0364ac70fa7f`, AgentWin11, Debug x64, MSVC/NMAKE, ordinary
guest user, build on host. Current unmodified application rebuilt without warnings
in the captured compiler output. Selection:

```cmd
tests.cmd -VM AgentWin11 -Pattern "01-stockage-sqlite\0[58]-*" -TimeoutSeconds 180
```

- `01-stockage-sqlite\05-Mutex.ps1`: **PASS**, 25.02 s total case duration. Actual
  external process locking/abandonment, ready WAL reads, bounded failed writes,
  preservation, retry and integrity. Shared mutex/SQLite lock wait: **3063 ms** in
  this observation. Three non-waiting mutex initialization attempts together
  reported **0 ms** at the test clock's resolution; non-waiting SQLite init also
  reported **0 ms**. These are fixture observations, not a zero-cost guarantee.
  This raw-store case alone does not exercise the product singleton or UI.
- `01-stockage-sqlite\08-RepriseTardive.ps1`: **PASS**, 15.86 s total case duration.
  The real application showed an enabled provisional Details view while the
  holder still held the gate; selected/focused `alpha`, then restored mode, icon
  size and exact named icon positions after release. Reopen verified persisted
  positions and existing search history. Provisional readiness was **3793.6361 ms**
  including startup and handling the initial storage-error dialog. This is not a
  maximum input-latency measurement. `PhysicalInput=false`: interaction uses
  native view interfaces and posted messages, not physical mouse/keyboard input.
- Controller, guest and regression summary: **PASS, 2/2**, no blocked/not-run
  selected case, exit 0, `StateRestored=true`, `ProductionUnchanged=true`, no
  cleanup errors. Executable SHA-256:
  `08501DD54BCDDF1161F3334B09C0D518AAF2D58D8F9521E647BF1E03E3A5C952`.

Compact raw evidence is preserved under [evidence](evidence/). Full run artifacts
remain under `build/regression/vm-152493c758bf44adb3ca0364ac70fa7f`.
Two launcher attempts preceding this run did not execute cases: the restricted
Restart Manager query failed; the direct elevated command then reported no
matching selection. The successful invocation used a local CMD wrapper preserving
the literal pattern. These are launch failures, not product-test results, and
were not counted as passes or silently merged into the completed run.

Not executed here: gated Shell/overlay/namespace/Explorer COM handlers, saturated
icon workers, a controlled stalled network filesystem, same-STA multiwindow input
latency, update-network cancellation, or the complete regression suite. These
remain qualification work, not verified fixes or confirmed real-world defects.

## Suggested work order

1. **R02, then R03:** qualify the actual blocking boundaries and make our parent
   and Quick Access navigation menus independent of optional slow work. These are
   contained changes with native-view preservation and existing async icon code
   to reuse. R03 is more than another icon conversion.
2. **R01 with R06:** opening preparation and obsolete results, including reopen,
   address input and group recall. Preserve canonical identity and one-window
   semantics across concurrent and cancelled requests. UI-native navigation itself
   remains a distinct boundary.
3. **R04:** prototype only the application-owned Shell menu sessions with a real
   controlled handler. Compare benefit with compatibility cost before extending
   the approach to the native content menu. Reusing an existing UI-owned COM
   object from a worker can simply route the work back to the UI apartment.
4. **R07 and R10:** explicit worker admission, progress of healthy targets and
   graceful shutdown. Do not replace a bounded pool with an unbounded thread per
   timeout, or destroy a still-used COM apartment to force process exit.
5. **R08/R09/R11 and remaining R05/R12/R13:** pursue according to controlled
   evidence and scope. SQLite has demonstrated recovery, not a global latency
   guarantee. Native view/automation/file-operation isolation is the expensive
   part; avoid an architectural rewrite based only on an API inventory. Notification
   coalescing deserves work only after measuring the actual repeated UI work.

This order differs from copying RustyFiles wholesale. No rendering rewrite,
in-house copy engine, SMB access veto, global priority change, extra persistent
watcher or process-per-folder redesign follows from this audit.

## Contract references

- [COM STA ownership, marshaling and message loops](https://learn.microsoft.com/en-us/windows/win32/com/single-threaded-apartments):
  a worker proxy is not proof of moving execution off an object's owner apartment.
- [SHGetFileInfoW](https://learn.microsoft.com/en-us/windows/win32/api/shellapi/nf-shellapi-shgetfileinfow):
  Microsoft's remarks recommend a background thread because the call can block UI.
- [IExtractIconW::GetIconLocation](https://learn.microsoft.com/en-us/windows/win32/api/shlobj_core/nf-shlobj_core-iextracticonw-geticonlocation):
  the documented `GIL_ASYNC`/`E_PENDING` route supports deferred extraction.
- [IExplorerBrowser](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nn-shobjidl_core-iexplorerbrowser):
  filtering callbacks and view/data-source ownership need specific qualification.
- [IContextMenu::InvokeCommand](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-icontextmenu-invokecommand):
  async invocation requires the thread-reference contract already used here.
- [SendMessageTimeoutW](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendmessagetimeoutw):
  timeout behavior depends on thread/message-queue relationships; multiple recipient
  requests do not create a single popup budget.
- [SQLite busy timeout](https://www.sqlite.org/c3ref/busy_timeout.html):
  bounds busy-handler sleeping on lock contention, not arbitrary storage I/O.

The audit introduces no Windows API implementation. Classic Win32/Shell contracts
were checked against official documentation; WinRT metadata is not a replacement
for these contracts.
