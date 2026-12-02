# Cancellable Jump List shutdown, 2 December 2026

Branch: `codex/jumplist-shutdown`. Current work starts at `03921992`, the
previous R10 qualification which reduced repeated mutex waits from roughly
18 to 8 seconds but still retained the first wait after closing all windows.
This update removes that remaining shutdown wait.

## Result and ownership

A real, continuously held `Local\FileSpacer.JumpListUpdate` mutex no longer
retains FileSpacer after its last window closes. Observed last-window closure
to normal process exit: **119.948 ms on Windows 11; 195.582 ms on Windows 10**.
The fixture still owns the mutex at the exit assertion. These are elapsed
responsiveness observations, not CPU savings or universal shutdown deadlines.

`ClosedWindows.cpp/.h` own one persistent COM STA, an auto-reset wake event and a
manual-reset stop event. Requests coalesce without an expanding queue. Its idle
message loop dispatches native callbacks. Failed thread creation can be retried;
a fully ended worker can be restarted by a later request. The idle worker does
not retain an ordinary application process reference.

`main.cpp` feeds startup into the same worker instead of starting another one.
After the existing window/COM/Shell reference protocol has committed to exit, it
signals stop and joins the actual worker thread, including the Shell wrapper's
COM teardown, before releasing application globals. The main STA uses
`CoWaitForMultipleHandles(COWAIT_DEFAULT)` so a marshaled COM callback can finish
on that STA during the join. The general reference
counter, close-request filter and ordinary main-loop dispatch are unchanged.

While the application is active, mutex contention retains the existing
10-second per-attempt limit. Shutdown interrupts that wait. A final pending
update may still acquire a free mutex immediately, but never waits for it;
this preserves the last closure's taskbar update when it is available without
contention. Work which already acquired its mutex is allowed to return normally.
No thread is killed and no live STA or callback context is abandoned.

## Executed validation

Host MSVC/NMAKE Debug x64 builds, dedicated Windows 10/11 VMs, ordinary guest
users and isolated settings/storage. All seven final case executions passed,
with `RunnerExitCode=0`, `StateRestored=true`, `ProductionUnchanged=true` and no
cleanup errors. This is a targeted selection, not the complete regression suite.

| Qualification | Windows 10 run | Windows 11 run |
| --- | --- | --- |
| Real application, held-mutex cancellation, release with another window still open, join of already admitted work | `05ca4acaa46040a5a75259dd50184d6f` | `e7ca30ae78134ef4a8ed438637a58318` |
| Durable mutex/worker regression, including main-STA COM callback at shutdown | `b94bf95800ec40f4a8311eac6a177f40` | `3c9bdc2004504861afd0be262702f296` |
| Native folder commands, Properties, focus and clipboard continuation | `1b8f94b984f44defad08473243de4384` | `5420e4b6761f4f5c97c9bfee80f4e74e` |
| Spatial persistence after closure | — | `6959489014114ebba3e43342160c0916` |

The application probe holds the actual mutex in another process. Temporary
instrumentation in `ClosedWindows.obj` records entry into the real multi-object
wait, its return index and the executing PID/thread. Two registered native views
share one PID/UI thread and remain usable for navigation, selection and Ctrl+L.
Closing the first window must not cancel the worker. Closing the last must end
the process while the fixture still owns the mutex; the observed return index
identifies the stop event, not a timeout or acquired mutex. Only one update STA
is observed, including startup. The ordinary executable is restored and its hash
verified after each probe.

Releasing the mutex while the second window remains open resumes the admitted
update. A separate gate immediately before `SHGetFileInfoW` holds already
admitted work: shutdown must retain and join its STA until release. This is a
lifetime qualification, not a third-party handler or stalled-SMB experiment.
Its elapsed duration includes an intentional 500 ms negative observation and
is not compared as a performance result.

The permanent `04-shell-sta/02-JumpListWorker.ps1` case uses extracted current
production state, mutex admission, worker and stop/join functions. Real Windows
mutexes check ordinary acquisition, stop with an available mutex, cancellation
under contention and ownership after an abandoned-mutex result. A controlled
external operation checks creation-failure recovery, coalescing, idle STA
callbacks, worker retirement/restart, the final coalesced update, complete thread
exit and rejection of requests after stopping. A real, standard-marshaled
`IStream` callback must execute on the original main STA while it joins the
worker. The fixture substitutes the external update, not a third-party Shell
provider. Watchdog expiry is a failure, never a pass.

Early runs `c3213f56a9ef4a9fa63dcccd4baa0498` and
`b47946a48a10470aacd383fe6d305b5d` failed the new fixture's restart assertion.
The fixture retained its old HWND after the owning thread ended. Diagnostics
confirmed a running replacement worker and the stale window value at attempt
five. The fixture now destroys its own window on its STA before retirement and
on the simulated cancellation path. These failures are not delivery passes.
An initial `/W4` empty-statement warning in the diagnostic-off helper expansion
was fixed by bracing the new conditional debug statement.

Run `3432b0b81fce43d4b938ccf830a192b5` blocked in the new COM callback test.
An initial join used `COWAIT_DISPATCH_WINDOW_MESSAGES`; a local diagnostic
reproduced `CO_E_NOT_SUPPORTED` (0x80004021), followed by a raw wait which could
not deliver the callback. Using `COWAIT_DEFAULT` instead completed the callback
and actual thread exit. Both final VM regressions cover this correction. The
blocked test helper and local diagnostic helpers were stopped after diagnosis;
no FileSpacer process was killed.

Normal final executable SHA-256:
`F9EFFDD99D9146A3DA887C02AA000D6659609322F0A839EB1A2C76F14D8C5893`.
Boundary-instrumented qualification executable:
`C0DC09FCE5FE7F7178394A24F88ADB0F5212F0C26BFACEA6E67FB972F7A085B4`.

## Static analysis and limits

**REVIEW.** clang-tidy 23.1.4 and Cppcheck 2.22.0 completed usable baseline and
final analyses of `ClosedWindows.cpp`, `main.cpp` and `JumpListWorkerTests.cpp`.
The modified header is covered through both product units; generated worker,
state, mutex and stop code is covered through the native helper. No timeout,
crash, missing clang dependency or reduced ATL coverage occurred. Configuration:
Windows x64/C++14/Debug, real MSVC/ATL 14.44.35207 and SDK 10.0.19041.0 for clang;
official Windows/ATL/SQLite models and local headers for Cppcheck. Its missing
system headers are intentional, including the SDK's quoted `ShObjIdl.h` include;
no missing project include or local parsing failure was found.

No new product diagnostic or confirmed defect remains. The new review item is
Cppcheck's three `uninitMemberVarNoCtor` advisories on the test-only `MutexProbe`
handle members. Every actual instance supplies all three handles by aggregate
initialization; its boolean members have explicit defaults. No default-created
instance is used. This is retained as a fixture advisory, without rewriting the
aggregate or suppressing checks merely to silence the tool. Existing product
advisories compare unchanged against the baseline. Previous developments' own
REVIEW verdicts remain unchanged.

Final Debug and qualification builds have no new `/W4` warning. Modified and
temporary PowerShell scripts parsed successfully. The native Shell view and
spatial persistence paths were exercised by the targeted application cases.

A provider which already acquired the mutex can still delay its owning STA and
therefore its final join. This work cancels our mutex wait; it does not promise
to interrupt arbitrary Shell/COM or filesystem calls. A contended final taskbar
update can be deferred until another trigger/startup, while closed-window history
remains durable in SQLite.

Only this summary and durable code/tests are retained. Temporary instrumentation,
logs, build outputs and VM packages are removed after qualification, without
creating another evidence archive or changelog entry. Public contracts checked:
[WaitForMultipleObjects](https://learn.microsoft.com/en-us/windows/win32/api/synchapi/nf-synchapi-waitformultipleobjects),
[MsgWaitForMultipleObjectsEx](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-msgwaitformultipleobjectsex),
[SHCreateThreadWithHandle](https://learn.microsoft.com/en-us/windows/win32/api/shlwapi/nf-shlwapi-shcreatethreadwithhandle),
[CoWaitForMultipleHandles](https://learn.microsoft.com/en-us/windows/win32/api/combaseapi/nf-combaseapi-cowaitformultiplehandles).
