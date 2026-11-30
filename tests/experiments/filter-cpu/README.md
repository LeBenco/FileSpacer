# Filter CPU experiment

The metadata/name cache was **rejected**. See [results](results-2026-11-30.md).
The product filter is unchanged; `metadata-cache.patch` preserves the rejected
prototype for inspection, not automatic application.

This optional experiment stays outside regression discovery. From the project's
x64 MSVC CMD environment, with a Release candidate already built:

```cmd
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tests\experiments\filter-cpu\Run-CpuFilterComparison.ps1 -ReferenceDirectory build\filter-cpu\reference -VM AgentWin11
```

The reference directory contains a matching `FileSpacer.exe` and
`FileSpacerFolder.dll`. The launcher checks the actual Release target users,
snapshots complete pairs, rejects identical pairs, stages its owned files in the
optional Stress suite, and runs reference/candidate/candidate/reference in the
dedicated VM. `finally` restores the candidate pair and removes owned staging
files. Logs and binary snapshots remain in `build/filter-app-cpu-<id>`.
An optional `-AlternativeDirectory` adds a balanced third arm.

Each process displays 1,024 alternating files/folders in the native Shell view,
Details mode, with live filtering enabled and mixed sorting disabled. Three
rounds of eleven prefixes, wildcard and absent-name queries include clearing
the filter. Each query must produce a new public `EnumDone` event and the exact
expected names, including queries whose result happens to equal the preceding
result. Normal application exit is required.

`GetProcessTimes` measures user plus kernel CPU of FileSpacer, including its
in-process Shell workers. The driver, other processes and time descheduled or
waiting are excluded. `QueryProcessCycleTime` is a second indication of CPU work;
frequency, cache pressure and VM scheduling still affect comparisons. No elapsed
time is used as a performance score or regression threshold.

Per-query counters span `SetText` through observation of the new `EnumDone`.
Exact name observations follow, outside that interval. These counters include
all application threads, message handling and polling served by the application;
they do not isolate `ShouldShow`. Whole-workload counters additionally include
identity checks and normal close. Startup and fixture creation are excluded.
Raw per-query CSVs and executable/provider hashes are retained with the results.
