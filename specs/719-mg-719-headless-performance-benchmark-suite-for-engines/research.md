# Research: MG-719 benchmark suite

- R1 Decision: repeated invocations x iterations with warm-ups and invocation-level summaries (Kalibera & Jones 2013,
  doi:10.1145/2464157.2464160: variance arises at the process level, so one process's iterations understate it).
  Rationale: the default 3 x 10 with 2 warm-ups is the prompt's design. Alternative: one long run (rejected).
- R2 Decision: report median, p95 and a bootstrap CI of the median, never a single run (Georges, Buytaert & Eeckhout
  2007, doi:10.1145/1297027.1297033: statistically rigorous performance evaluation). Rationale: medians resist outliers;
  the CI says how sure. Alternative: mean and standard deviation (sensitive to outliers).
- R3 Decision: host metadata from Windows system calls in the handler only: CPU brand string from `__cpuid`
  leaves 0x80000002..4, logical processors from `GetActiveProcessorCount(ALL_PROCESSOR_GROUPS)`, RAM from
  `GlobalMemoryStatusEx`, OS build from `RtlGetVersion` (ntdll, loaded with GetProcAddress, no manifest dependency);
  peak working set from `K32GetProcessMemoryInfo` (kernel32, no psapi import). Rationale: no new link dependency for
  mg_studio_cli. Machine and user names are never read.
- R4 Decision: the schema check is a C++ test program; JSON Schema file published for readers and validated by the
  program's structural rules (required keys, types, enums) mirrored from the file. Rationale: owner C++-first rule.
- R5 Decision: no load figure. Windows has no load average; the report says so and the bench never refuses to run.
- R6 Decision: no timing assertion anywhere; tests are RUN_SERIAL and labelled `bench` so timings are not disturbed and
  the suite stays stable.
