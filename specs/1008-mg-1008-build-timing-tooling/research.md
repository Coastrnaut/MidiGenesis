# Research: MG-1008

## R1 Report stability
- Decision: new data only in `<LABEL>.manifest.json`; the report JSON and its field list stay as recorded in
  tests/repo_check/r6-288/expected-fields.json. New step names avoid `warm-build`, which the Round 6 test expects to
  be refused.

## R2 Microsecond timestamps
- Decision: `file(TIMESTAMP <f> v "%s%f" UTC)` (CMake 3.23+ supports %f) gives a sortable number; equal values mean
  stale. Before touching, the runner waits until the current second differs from the output's last second (at most
  1 s, `execute_process(COMMAND ${CMAKE_COMMAND} -E sleep 1)` only when needed) so a coarse file system still orders.

## R3 Token probe
- Decision: `file(LOCK <dir>/<name>.lock GUARD PROCESS RESULT_VARIABLE r TIMEOUT 0)`, release on success; non-zero r
  means held. Files that do not exist are not created (only existing token-N/test-N/gate locks are probed).

## R4 Host id
- Decision: `cmake_host_system_information(RESULT h QUERY HOSTNAME)` plus the logical processor count, SHA-256, first
  16 hex digits.

## R5 Test-set map
- Decision: `ctest --show-only=json-v1` in the binary folder, `string(JSON)` over `tests[*].name`, sorted, joined by
  newline, SHA-256.

## R6 Fixture test and gate lock
- Decision: the driver plants its own token folder and holds `gate.lock` with `file(LOCK ... GUARD FILE)` around one
  child runner call, so the child sees it held; the real token folder is never used by the test.
