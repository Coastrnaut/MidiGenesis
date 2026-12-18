# Contract: docs.failure_paths output

Script mode: `cmake -DSRC=<repo root> -DBUILD=<build dir> -DCTEST=<ctest> -DWORK=<scratch dir> -P failure_paths.cmake`.

- Success (exit 0), last line: `failure_paths: OK <N> paths (<C> covered, <O> open); 6 planted cases rejected`.
- Failure (non-zero exit via FATAL_ERROR): `failure_paths: <id>: <problem>`, one problem per run, for example
  `failure_paths: S-03: test test_missing_name is not registered in this build` or
  `failure_paths: T-02: heading 'No such heading' not found in docs/mcp/README.md`.
- Planted cases (each must be refused with the expected problem): unknown test, missing heading, missing guide file,
  malformed row (wrong number of columns), open row without a reason, covered row without a test.
- Registration: `docs.failure_paths`, LABELS docs, TIMEOUT 60.
