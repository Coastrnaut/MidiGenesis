# Contract: ledger_cpp.r7_portable

- Command: `cmake -DREPO=<repo> -DSCRATCH=<dir> -P tests/ledger_cpp/r7_portable.cmake`.
- Scan: every `.cpp` and `.h` under the listed tool folders (tools/ledger, tools/job_run); line comments (`//`) are skipped; a hit prints
  `DEFECT <rel>:<line> <pattern>`.
- Self-test: copies one scanned file into SCRATCH with a planted `#if defined(_WIN32)` line, scans it and requires one
  DEFECT; then scans the real tree.
- Pass line: `r7_portable: OK (<n> files, self-test detected the planted defect)`; any real hit: FATAL_ERROR.
