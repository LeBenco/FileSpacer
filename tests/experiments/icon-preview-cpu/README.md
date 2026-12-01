# Icon preview CPU attribution, 1 December 2026

No additional product optimization is retained from this investigation. The
dominant remaining work is the native view's size change and the adjustment to
the required Explorer-style spacing. Skipping either operation would change
the requested presentation. Replacing the Shell view, expanding private control
access, repeating already rejected redraw experiments or toggling automatic
arrangement as a workaround is outside the chosen approach.

The diagnostic uses main `37a7e175`, Debug x64, Windows 11, 5,000 local files,
free Icon placement and a complete selection. Temporary scopes in
`FolderWindowViewMenu.cpp` read `GetThreadTimes` and `GetProcessTimes` around
existing operations. They print calling-thread and process user plus kernel CPU;
no elapsed-time score is used. There is one warm-up followed by two preview and
cancellation rounds. All exact selection, focus and normal-exit assertions pass.

| Phase | Calls | Total thread CPU, ms |
|---|---:|---:|
| Native display command | 3 | 4,453.125 |
| Native restoration of the original mode | 3 | 4,453.125 |
| Apply required icon spacing | 6 | 4,453.125 |
| Capture positions | 3 | 562.500 |
| Restore position chunks | 120 | 906.250 |
| Restore selection | 3 | 15.625 |

Process CPU equals calling-thread CPU for these aggregated observations. These
are nested diagnostic scopes, including warm-up; they must not be added to
whole-application measurements or used as a comparative performance result.
Short scopes can account zero CPU at the OS counter resolution. Instrumentation
and logging also affect execution. The separate application's measured interval
excludes warm-up and includes observation and normal close; its 15,703.125 ms
therefore has different boundaries.

The reference spacing measurements themselves are already cached. In this
trace the view resets the pitch after a size change: medium Icons needs
76 x 69 pixels rather than 93 x 98, and extra-large Icons needs 375 x 277 rather
than 271 x 314. The subsequent spacing write is required for the existing
presentation, rather than a redundant lookup that can simply be removed.

The original source was restored byte-for-byte, checked against Git, then the
normal Debug binary was rebuilt. No instrumentation or alternative behavior
remains in product code. `measurements` retains the raw phase observations,
summary, application counters and provenance. The full diagnostic source,
launcher, logs and VM package are retained with the archived build evidence.
No new permanent regression or performance threshold is introduced.

The [final cumulative comparison and validation](../combined-cpu/README.md)
cover the already integrated changes and affected regression boundaries. A
separate automatically arranged Icon preview workload reuses the same exact
selection checks so the real old executable can be compared without its known
free-placement selection-loss failure. That workload is distinct from this
diagnostic and does not change application code.
