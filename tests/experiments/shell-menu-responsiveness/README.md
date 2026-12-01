# Shell menu apartment qualification

The completed product qualification and its receipts are described in [DELIVERY.md](DELIVERY.md).

The following is the historical first R04 prototype, following the responsiveness audit and the
navigation-preparation integration at `e03b880c`. That prototype changed no production C++.
It qualifies native menu execution ownership before attempting product adoption.
The native ExplorerBrowser view remains outside this prototype.

## Executed comparison

The DLL is a real registered `IShellExtInit`/`IContextMenu3` extension using the
Apartment threading model. It is registered only for a unique private file type
under HKCU. Existing associations and classes cause refusal; they are never
overwritten. The executable creates a fixture of that type, reconstructs its
native Shell item and calls `BindToHandler(BHID_SFUIObject)`. Windows merges the
extension into its real item menu; the host does not replace that menu with a
fake `IContextMenu`.

Three phases have separate explicit entered/release gates: `QueryContextMenu`,
`WM_INITMENUPOPUP` forwarded through the native `IContextMenu3`, and numeric
`InvokeCommand`. The submenu phase forwards the documented message directly;
it does not simulate physical input or qualify a displayed popup's modal loop.
The controlled command is synchronous, without `CMIC_MASK_ASYNCOK`.

Two visible host windows are verified to have the same PID and UI thread. While
the extension is positively held, a controller checks a bounded message reply,
posts a sibling command that updates its caption, and requests origin closure.
It records whether those actions finish before releasing the handler. Completion
must reject the closed origin, release every handler and finish COM cleanup on
the calling apartment. The gate watchdog is a failure, never a successful result.

| Model | Windows 11 | Windows 10 |
| --- | --- | --- |
| Native menu created/called on UI STA | Three phases exercised; UI command and closure blocked until release | Same result, three phases |
| UI-created menu marshalled to worker | Three phases exercised; handler still executes on UI and blocks it | Marshaling rejected before any phase, `0x80040155` (`REGDB_E_IIDNOTREG`); all three proxy phases unqualified |
| Item reconstructed and menu fully owned by worker STA | Three phases exercised; reply, command and closure complete while gate is held | Same result, three phases |

These are nine executed phase observations on Windows 11 and six on Windows 10,
plus the explicit Windows 10 marshaling refusal. The unavailable proxy arm is
not counted as three successful phases. Each OS runs one specialized VM case,
not an application regression suite.

The UI-owned proxy also fails `GetCommandString(GCS_VERBW)` on Windows 11 with
`0x800706F4` (`RPC_X_NULL_REF_POINTER`), without entering the extension method.
Both native-owning models return the exact controlled canonical verb. The probe
retains the documented null reserved argument. It records this proxy failure
separately, then uses the native numeric command identifier to locate invocation
execution; it does not report canonical-verb compatibility for the proxy.
The SDK IDL declares `IContextMenu` local. A successful marshal is therefore not
treated as proof that all methods or Shell implementations are interchangeable.

## Decision and next boundary

Reject a worker proxy to a live UI-owned menu as an isolation strategy. Independent
native construction is promising for item menus: the controlled extension stays
off the UI through all three phases and retains its canonical command.

The next qualification must exercise actual popup ownership, activation, recursive
Quick Access popups and teardown while the origin disappears. It must then compare
the native folder menu's view site, New/rename behavior and asynchronous command
thread-reference lifetime. These involve callbacks into a live view and have a
higher compatibility cost than item-menu construction. No independent background
menu or view-menu replacement follows from the present result. No production
responsiveness gain or CPU saving is claimed by this prototype.

## Running and receipts

Use the repository's CMD/MSVC environment and a configured dedicated VM:

```cmd
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tests\experiments\shell-menu-responsiveness\Run-Probe.ps1 -VM AgentWin11
```

The launcher stages only this selected case and its three sources into an unused
slot, calls the existing VM transport, then removes those staging files in
`finally`. Nothing is added to default regression discovery. Host UI is not used.
Application binaries are required for normal packaging; this qualification reused
the byte-verified binaries of the integrated navigation lot, without rebuilding
unchanged product sources. Only the two new Debug `/W4` helpers were compiled.

Final Windows 10 run: `ec66f2def9044d6fb1049e109b1bf75d`.
Final Windows 11 run: `b303409458924516a9d4f345eeb43a6f`.
Both caller/controller/guest results are PASS with caller exit 0,
`StateRestored=true`, `ProductionUnchanged=true` and no cleanup error. The case
also removes and verifies every private association. Each helper has a 60-second
failure watchdog, followed by registry cleanup; no FileSpacer process is killed.
The final Windows 11 run reuses all 22 package files from the Windows 10 build,
verified byte for byte before the standard transport refreshes its manifest.

Earlier failed runs remain failures: three preparation attempts exposed export,
include and helper-name errors before guest execution; the first Windows 11 run
stopped at the proxy verb failure; the first Windows 10 run stopped at the proxy
marshaling refusal. Subsequent comparison records those limitations explicitly
instead of assuming every model is supported. Earlier successes are not added
to final counts. Compact raw receipts, source/binary hashes and analysis output
are preserved in [evidence](evidence/).

## Static analysis

**REVIEW.** clang-tidy 23.1.4 and Cppcheck 2.22.0 completed all four final analyses
on both new C++ units; both include `MenuProbeControl.h`. Windows x64, C++14,
Debug `/MTd`, actual MSVC/ATL 14.44.35207 and SDK 10.0.19041.0 headers for clang;
official Windows/ATL models and local headers for Cppcheck. Actual compiler macros
record MSVC 19.44.35230; clang uses the matching full compatibility version. No
timeout, crash or ATL coverage reduction occurred.

- Cppcheck `danglingLifetime`: the UI-only `current` pointer is set to the live
  automatic session; its destructor destroys the two windows while fields remain
  alive, then clears the pointer before session lifetime ends. Threads are joined
  before normal teardown. Retained as a reviewed false-positive lifetime report.
- Cppcheck `functionStatic`: optional static qualification of the registry helper.
- clang `bugprone-easily-swappable-parameters`: two fixed COM ABI signatures and
  the private registry helper's string parameters; no observed argument swap.
- clang `performance-no-int-to-ptr`: documented `WM_INITMENUPOPUP` carries its
  `HMENU` in `WPARAM`; the fixture performs the required handle conversion.
- clang `bugprone-std-exception-baseclass`: a local sentinel distinguishes an
  unavailable control from failure; it is caught explicitly in the same main
  function and never escapes a COM callback or thread entry.
- `_WIN32_WINNT` reserved-identifier warning comes from unchanged `src/common.h`.

No confirmed new defect remains from these analyses. No diagnostic is suppressed
and no source is changed solely to obtain a clean tool report. Runtime probe
cleanup and private registry ownership were tightened before final qualification.

Public contracts checked:
[extension registration](https://learn.microsoft.com/en-us/windows/win32/shell/reg-shell-exts),
[menu message forwarding](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-icontextmenu3-handlemenumsg2),
[canonical verbs and the reserved null argument](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-icontextmenu-getcommandstring),
and [invocation/thread references](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-icontextmenu-invokecommand).
