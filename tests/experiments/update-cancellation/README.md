# Automatic update cancellation, 2 December 2026

This is the automatic-update part of R10 in the
[responsiveness audit](../responsiveness-audit/README.md), developed from
`afcd30a9` on `codex/update-cancellation`. R07's immediate icon fallback was
already implemented and covered by the navigation work; it is not a new change.
The completed item-menu worktree was removed after its entire ignored build
directory was moved to the main checkout's
`build/archives/shell-menu-responsiveness-afcd30a9-20261202/build` (27,461 files,
4,228,960,003 bytes). Its branch and committed compact evidence remain intact.

## Cause and change

Previously, `stopUpdateChecks` set an atomic flag that was checked between
`InternetOpenUrlW`/`InternetReadFile` calls. A synchronous call already waiting
for a response could not observe it. `waitForUpdateThread` subsequently joined
that worker without a timeout. This retained the process after its windows
closed; it was not a demonstrated freeze of the file view during the download.

`Update.cpp` now uses WinINet's asynchronous request protocol on the same single
worker. The worker waits for completion or a cancellation event, closes its own
request only after the initiating API has returned, and keeps its callback context
and read buffer alive through `INTERNET_STATUS_HANDLE_CLOSING`. It never closes a
synchronous request concurrently, kills a thread or releases live callback data
on a timeout. Resuming the UI does not reset a previous worker's cancellation;
the event resets only before a new worker starts after its predecessor finishes.

Windows proxy configuration, HTTPS certificate validation, native redirects,
existing 15-second network options, no-cookie/no-cache flags, manifest size limit
and parsing/error semantics remain in use. `Update.h` adds a borrowed optional
cancellation event. Existing manual callers continue to use their atomic flag
between operations; their cancellation while I/O is pending is not improved by
this work. Installer downloading and installation are unchanged.

## Executed qualification

All runs below used host MSVC/NMAKE compilation and the existing VM transport,
ordinary guest users and isolated test state. The final five runs have
`RunnerExitCode=0`, `StateRestored=true`, `ProductionUnchanged=true` and no cleanup
errors. The seven final case executions passed; this is a targeted selection,
not the complete regression suite.

| Run | VM / scope | Result |
| --- | --- | --- |
| `979f434124bf4ce4b31bba018d2ae9c8` | Windows 11, previous production network code included in native control | Both header and body stages still held the worker after 2 seconds; it joined after releasing the server. This is a successful reproduction, not a successful cancellation. |
| `fceb8f34b9e14fe1b14ecc46abd46b15` | Windows 11, both permanent update cases | 2/2 PASS. Stop-to-join 1.598 ms at headers, 0.442 ms during the body read, with the server still held. |
| `bbb87ecb65bc417cadb36d27e01b2d54` | Windows 10, both permanent update cases | 2/2 PASS. Stop-to-join 3.016 / 0.713 ms. |
| `59343a1518ac4541a5dec5c2c7b534e7` | Windows 11, real application process, endpoint instrumentation only | PASS. Last-window close to process exit 166.289 / 148.136 ms at headers/body, without returning a response. |
| `b6ea787146cf4cbc89740afb1b77079d` | Windows 10, same application probe | PASS. Last-window close to process exit 167.045 / 131.359 ms. |
| `7ab72e0406674d999d0479b20cb35108` | Windows 11, unredirected production HTTPS endpoint | PASS. Parsed the actual GitHub v1.6.1 manifest through the normal Windows network settings; no installer was downloaded or executed. |

These are elapsed responsiveness observations, not CPU savings or universal
deadlines. The old control's 2-second observation is a lower bound, not a measured
maximum delay. The process probe first exercised selection in its real registered
native Shell view; it held the response until after checking normal process exit.

The durable `10-manifeste-maj/02-AnnulationReseau.ps1` test includes the real
production update worker and WinINet calls. Only scheduling settings and network
destination are substituted. A loopback server holds complete HTTP requests at
headers or at a verified entry into `InternetReadFile`; cleanup always releases
the server. The case also checks cancellation surviving a UI resume, a subsequent
automatic request, normal and redirected responses, 404, malformed/oversize
manifests and preservation of the caller's prior output on failure. It needs no
public network access or changes to the user's registry/proxy settings.

The application probe substitutes the endpoint in `Update.obj` only. All other
objects, the native view and main-loop shutdown are the normal product. The
normal executable is restored and its SHA-256 verified after each probe. Its
temporary staged scripts and live-endpoint helper have been removed from default
test discovery; diagnostic inputs are retained only in the evidence archive.

Earlier failures are retained: `3a1390cf5b2c4a99b5c2ba99f0435c84` failed to load
the native helper because its Common Controls v6 manifest was absent; the case
now requests the existing `-CommonControls` support. `c7dcfd9303264274814e81804e57ef95`
reproduced the header wait but failed the body control because cancellation could
occur before the read began. The corrected probe observes entry into the native
read and withholds all body bytes. `09f3442bd3794af2bf8e53a14960f25c` is an earlier
candidate pass with that weaker body precondition, not additional final coverage.

## Static analysis

**REVIEW.** clang-tidy 23.1.4 and Cppcheck 2.22.0 completed all five units/arms
each: unchanged `Update.cpp`/`UpdateInstaller.cpp` at the main baseline and both
candidate units plus `UpdateCancellationTests.cpp`. The modified header is
covered through all three candidate units. No crash, timeout, missing clang
dependency or reduced ATL analysis occurred. Real MSVC/ATL 14.44.35207 and SDK
10.0.19041.0 headers, Windows x64, C++14 and the appropriate Debug definitions
were used. Cppcheck uses official Windows/ATL/SQLite models and local headers;
configuration checks show only intentionally omitted system headers, no missing
project include, parsing failure or unknown macro. Debug application and probe
builds completed without new `/W4` warnings.

No new confirmed defect remains. The new review items are:

- WinINet's fixed callback signature triggers swappable-parameter and
  integer-to-pointer advisories. Its documented context is a `DWORD_PTR` holding
  the address of the live request.
- The read buffer is an output buffer. Only the successfully completed byte
  count is appended; Cppcheck's uninitialized-member warning does not identify a
  read before WinINet writes it.
- Test-only advisories concern the intentional production `.cpp` inclusion,
  fixed flag operations, enum/parameter style, the forced-enabled scheduling
  stub, a copy already deleted implicitly by `unique_ptr`/`future`, the local
  never-copied socket guard, static fixture-string allocation, and a hypothetical
  `future_error` on `wait()` despite the preceding `valid()` check.

Cppcheck's two `updateThread` use-after-release reports are reproduced on the
unchanged baseline: these branches test whether the external thread handle was
already closed/null. Existing version-bit operations and enum/configuration
advisories are also present in the baseline. No checks were suppressed and no
source was changed merely to silence these diagnostics.

## Evidence and limits

[evidence/index.json](evidence/index.json) identifies source/binary hashes, all
nine runs and archive contents. [evidence/qualification.zip](evidence/qualification.zip)
preserves logs, results, native control/helper binaries, analysis commands and
diagnostic inputs. Full raw builds remain in this worktree's ignored `build`.

The normal executable SHA-256 is
`7173AF06C1C6E3FC4CF05C52BB37C084605667D2645D8D7B70DA82025FF92EC8`;
the endpoint-instrumented executable is
`15C420ED53E06A7C03FA3AD282A37EC91A6174CE2EC463327698E17AEA40C29E`.

Controlled DNS/proxy-discovery/connect stalls were not independently injected;
the final callback still follows the OS's teardown contract, not an application
deadline. Jump List process references, startup helper joins, manual-check and
installer-job cancellation remain separate R10 work. No Shell-view replacement,
global timeout, rendering/CPU claim or extra changelog entry follows from this
qualification.

Public contracts checked against the installed SDK and Microsoft documentation:
[InternetConnectW](https://learn.microsoft.com/en-us/windows/win32/api/wininet/nf-wininet-internetconnectw),
[HttpSendRequestW](https://learn.microsoft.com/en-us/windows/win32/api/wininet/nf-wininet-httpsendrequestw),
[InternetReadFile](https://learn.microsoft.com/en-us/windows/win32/api/wininet/nf-wininet-internetreadfile),
[InternetSetStatusCallbackW](https://learn.microsoft.com/en-us/windows/win32/api/wininet/nf-wininet-internetsetstatuscallbackw),
[InternetCloseHandle](https://learn.microsoft.com/en-us/windows/win32/api/wininet/nf-wininet-internetclosehandle).
