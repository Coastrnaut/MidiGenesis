# Quickstart: MG-1083c2

1. Build through the build token (agent-ninja-release).
2. `ctest --preset agent-ninja-release -R "^(evidence\.r7_run_entry|evidence\.r7_run_rendering|research\.r7_runner_context|evidence\.r7_oracle_runner)$" -j 4 --timeout 1800`
   through the test token: expect 4/4 and the pass lines with check counts 137, 95 and 16 (or the documented counts).
3. Mutation proof: `cmake -DROOT=<repo> -DBIN=<Release> -DPYTHON=<python> -DORACLE=<build>/evidence/r7-oracle/runner
   -DWORK=<scratch> -DLOG=<log> -P evidence/mutation-run.cmake` (before the harness files are deleted): every line
   `agree`.
4. Census: `^governance\.(r8_python_census|r6_no_python_tooling)` pass.

## Run record (T016, 2026-12-10)

Targeted run of 459 tests: 455 pass. The 4 failures are the known base failures. One new failure (the holdout-name scan flagged a harness comment) was fixed and rerun green. See evidence/targeted.txt.
