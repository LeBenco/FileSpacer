# Folder icon and Quick Access menu qualification

## Result and scope

The folder icon's item menu and Quick Access (including the native context menu
of a destination) now prepare, display and invoke native Shell handlers on
independent OLE STAs. The embedded ExplorerBrowser view, its content/background
menus and the View/New menus retain their existing implementation. The original
`BHID_SFUIObject` binding, namespace PIDLs, native command handlers and
`IContextMenu2/3` message forwarding are retained.

This changes responsiveness under provider delays, not the provider's execution
speed. A slow extension can still delay its own menu or command. The observed
gain is that another folder in the **same process and UI thread** accepts an
actual mouse click and Ctrl+L while the native extension is positively held at
an entered/release gate. No CPU saving or percentage acceleration is inferred.

## Decisions established by experiments

* Marshaling a UI-created menu does not isolate its callbacks. The initial
  apartment qualification established execution on the original owning STA.
* A popup owned by the source window recouples input queues. Message pings can
  succeed while real input remains blocked. The physical popup comparison
  requires real input for the unowned alternative; it records the owned
  alternative's failure instead of treating a message reply as responsiveness.
* A short-lived worker breaks native Properties on both Windows versions:
  `InvokeCommand` returns success without a property sheet. Keeping its STA
  alive and pumping restores the sheet. Removing ASYNCOK, changing the owner,
  using GetUIObjectOf or draining the currently queued messages did not fix the
  short-lived variant. Those variants were rejected, not shipped.
* The retained design has **two lazy persistent STAs**, each with an unowned
  hidden tool window. At most one request is admitted per lane. A busy native
  callback reserves its lane too; no expanding thread pool or unbounded queue
  is introduced. Capacity exhaustion reports the existing error path and leaves
  the UI available. Cancellation never waits for a provider.

Native continuations and delayed OLE clipboard rendering can outlive the menu
session without retaining the published Shell thread reference. Therefore the
apartment and host survive session cleanup. Menus, bitmaps, handlers and source
properties are cleaned on their owning STA. A published per-command thread
reference and process lifetime guard cover explicitly asynchronous native work
and its cleanup. Pending menu preparation does not keep the last folder open.

The hidden owner takes the source window's bounds, AppUserModelID, UI language
and current keyboard layout. Reused lanes refresh the layout before activation;
a layout selected inside the menu is retained when the source becomes active
again. Copied inputs and results cross threads; live UI objects and menu COM
interfaces do not. Source tokens reject cancellation/completion for obsolete
sessions and recycled handles.

## Compatibility corrections made during qualification

Quick Access's root popup must not use `TPM_RIGHTBUTTON`: a right click opens the
native destination menu rather than selecting the destination. Cancelling a
recursive native popup must also dismiss the root when the source has gone.
Ordinary submenu cancellation still resumes the original root unchanged.

Independent popup activation can report a null previous/next HWND. Focus must
survive that transition and a click on the source caption, including the later
WM_SETFOCUS/SC_MOVE sequence. The bridge preserves the address editor's text,
selection and focus, the active caption and the pressed folder icon. It resumes
ordinary deactivation when another window actually becomes active. Layout/focus
restoration checks for reentrant replacement of the current session.

A null foreground window is an activation transition, not evidence that the user
has left the source. Completion retains the focus snapshot through this gap and
through this UI thread's pending WM_ACTIVATE. A temporary
[foreground WinEvent subscription](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwineventhook)
only posts a token-checked completion back to its registering UI thread; it
neither injects code into other processes nor polls. The scoped hook is removed
on completion or cancellation on that same thread, following the
[UnhookWinEvent contract](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-unhookwinevent).

Canonical output is interpreted only after GetCommandString succeeds, retaining
the original UI implementation's result guard. The controlled extension's phase
five writes Rename but returns failure for both Unicode and ANSI requests.
Control run `54921ccd9ac24684b6fee664177b7274` on the unguarded binary fails with
zero native invocations and a caption Edit foreground. The restored guard invokes
the exact numeric native command once on its owning STA and leaves the view
focused, without changing folder contents.

The native Rename verb returns to the existing caption editor on the UI. Other
verbs stay with the native handler. Quick Access retains its source-window
preference and Ctrl inversion, including Ctrl already held before crossing into
the menu's independent input queue. Native copy/paste is checked after closing
and reusing the menu STA and from a separate application process.

## Executed validation

The final targeted application runs use Debug executable SHA-256
`BE024D91C405653B94F5802B12B09D3B8D08BFF92953765DC5A3D5577544D707`.
Build and native helpers use MSVC/NMAKE on the host. Input is confined to the
dedicated VMs; no host input fallback is used.

| Qualification | Windows 10 run | Windows 11 run |
| --- | --- | --- |
| Physical owned/unowned popup comparison (4 observations each) | `1cf621fa44a84004b69808fae1df8ed7` | `5012de22e83b4fab97503471e3e82838` |
| Folder item: Query, submenu, Invoke, asynchronous thread reference; bounded capacity and recovery | `2e80a9f229a242a6bb9402835fe5656e` | `2e1237e5f5f244e8b83f53ba31b50c35` |
| Quick Access native destination: the same four phases | `ed55f730096a442a9ebeaca1ea278938` | `a274aed084c74e9ea204e9d445c73843` |
| Last-window exit while Query remains held | `7e4c816019ee42339af75f3e8b0ad770` | `91f1440569bf4c55b737459c4eebedc2` |
| Nonzero owner bounds, reused-lane keyboard layout and in-menu language change | `c3b9e731e5054feebdc52bd80dde69db` | `9916388ca087499abfedeab206e6296e` |
| Failed canonical verb with misleading Rename output | `7e344672d7444062a5200393b447d4b4` | `7810758b96c84524a4e2295759ceea28` |
| Native folder commands/focus/clipboard/Properties and Quick Access Ctrl policy | `3bb2f27455584b74b339451977a371b4` (5/5) | `e21e1951b1e940ddbf0b1158ee766d05` (5/5) |

The physical popup comparison is a standalone native helper, not an application
test. Its packaged application binary is an unused transport dependency. In
application gate tests, a watchdog timeout always fails. Query/submenu/Invoke
and retained-reference observations include physical sibling input before gate
release, source closure, stale-action rejection and clean process exit. The
capacity observation holds two independent Query calls, rejects a third request
without losing input and verifies a real menu after both lanes recover.

The exit-only observation deliberately terminates the process normally while a
handler is still held: its recorded live count is one at process exit. This is
not claimed as per-handler destructor cleanup. Ordinary released observations
require zero live handlers. Retained-reference observations require the process
to remain alive after all folders close, then exit after release.

Full Windows 11 regression: **123/123 PASS**, run
`4d5ea082e0454f82a9824eeecffdbeb6`, executable
`7032A6F8E818222F2EC4592D166662765BD5C93042F4D5D8B8B62849367BA9FF`
at source revision `73b6edd2`.

That full pass precedes only the restored GetCommandString result guard. The
final binary reruns all five affected menu cases on both OS versions, the
controlled failing-verb case and the specialized qualifications above. The full
suite is reused for unchanged behavior; it is not presented as an execution of
the final binary. No product code changed after the final targeted validations.

The preceding full run `67d4e4bccb9345fa9c04b2f0925d13cb` is recorded as a
**122/123 failure**, not a delivery pass: Windows 11 lost address focus after
an outside caption click. Trace `bd99fad56fb04b3ab91324a587590d46` reproduces it:
Complete arrives while foreground is null, before WM_NCLBUTTONDOWN/WM_ACTIVATE.
The old completion path hides the editor before source activation can restore
its focus. The correction passes the complete native-command scenario in
`dbceeed7dd574f5b8ed800f1b3bd7b09` on Windows 11 and all five menu cases in
`fcb4ece0030f4abbb9326e622585c5d5` on Windows 10, including Properties receiving
foreground without any test activation. The final full suite includes that
strengthened assertion too. These earlier diagnostic runs have distinct
qualification scopes and do not add final-code coverage.

Three precondition failures remain recorded as failures:
`1f073ea8535d4f6880e0cb87eb9c6c88` (Quick Access),
`0ccd500a1f344c0fabb62c8b104e0f58` and
`0f31be765b4146b0b88427e308903bd1` (exit). The intended extension gate was not
entered, so none qualifies callback isolation. Diagnostics confirm the exact
eligible Desktop path and show correct source focus/menu ownership in the exit
attempt. Successful instrumented and breadcrumb controls do not replace the
original failures.

The fixture protocol omitted the documented
[association-change notification after handler registration](https://learn.microsoft.com/en-us/windows/win32/shell/reg-shell-exts).
Both installation and removal now notify the Shell synchronously. Quick Access
also establishes physical pointer motion, exact popup exposure and the intended
native highlight before one right click. These fix concrete fixture omissions
without extending timeouts or retrying gestures. The final uninstrumented runs
above reach every required gate with that protocol. The observations do not establish
which internal Shell cache or input ordering caused each earlier missed gate.

The permanent addition is one native folder-command scenario, covering the
fragile activation and continuation boundary. The existing Quick Access scenario
also checks Ctrl held before popup activation. Controlled stalls, capacity,
process-exit gates and owner-layout qualification remain specialized experiments
outside default discovery. No stress matrix is added to ordinary regression.

Run the specialized cases from the repository's CMD/MSVC environment:

```cmd
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tests\experiments\shell-menu-responsiveness\Run-Probe.ps1 -VM AgentWin11 -Case Application
```

Other explicit cases are `Apartment`, `Popup`, `ApplicationQuick`,
`ApplicationExit`, `Attributes` and `VerbFailure`. Attributes requires two already loaded
keyboard layouts and never installs a layout. Each launcher refuses existing
staging targets and removes only its own temporary staging files. Registry
fixtures refuse preexisting private keys and remove their registrations in
cleanup; normal user associations and production preferences are preserved.

## Build, analysis and remaining limits

The final Debug build completed without a `/W4` warning. clang-tidy 23.1.4 and
Cppcheck 2.22.0 completed all seven final translation units, with hashes matching
the delivered sources. Five unchanged units reuse the final foreground-fix
receipts; ShellItemMenu and the extension are reanalyzed after the last guard.
The modified product headers are covered by ItemWindow,
FolderWindowMenus/FolderWindow, PathBar and ShellItemMenu; the probe header by
both native helpers. The profile is Windows x64/C++14/Debug, real SDK 10.0.19041.0
and MSVC/ATL 14.44.35207, exact compiler compatibility 19.44.35230. Cppcheck uses
its official windows, microsoft_atl and sqlite3 models without full system
headers. Its configuration checks finish without local parse/include failures.
The existing product units are compared against `e03b880c` analysis receipts.

Static analysis verdict: **REVIEW**, independently of the passing build/tests.
There is no confirmed outstanding new defect, no missing unit, no analyzer
timeout/crash and no reduced ATL coverage. Retained diagnostics are:

* Cppcheck's `accessMoved` for the moved-from shared_ptr is a false positive:
  moving a shared_ptr empties its source, which remains valid. The subsequent
  test intentionally detects a newer session installed by a focus callback.
* Its constant-condition reports span atomic cancellation and external native
  calls (`usable`, `PostMessage`, `reported`); those values can change. Keeping
  the guards is deliberate.
* Its probe `danglingLifetime` report ignores Session's destructor, which
  destroys the windows and clears the UI-only global while the object is still
  alive; helper threads are joined first. Aggregate search/popup fields are
  initialized at each use. The probe's ignored button-creation result cannot
  produce a passing input test: later child/geometry checks are mandatory.
* Other new diagnostics concern optional COM-pointer moves, enum storage size,
  local scope/shadowing, algorithm style and Win32 integer/pointer ABI uses.
  These suggestions do not justify unrelated source changes. Inherited header
  and existing-unit diagnostics are retained in the baseline comparison.

Qualification found and fixed actual menu cancellation/focus defects and the
test extension's last-reference cleanup ordering. The caller also avoids opening
the old controller-state generation during its initial Set-Content rewrite;
the failed pre-guest launch was diagnosed with a controlled file-sharing
reproduction. Protected controller files are unchanged.

This is not a guarantee for every installed third-party extension. In-process
extensions can still crash the process, block their lane indefinitely or impose
their own modality. No forced thread termination is introduced. The tested
boundary is native item menus without a live view site; this does not establish
safe isolation of view/background menus.

After validation, raw logs, build archives, binary evidence packages and the
historical prototype report were removed at the user's request. This report
retains the useful results, run identities, final binary identity, diagnosed
failures, static-analysis verdict and compatibility limits. Product code and
test sources remain in Git; the removed material remains in earlier commits.
