# Contract: build.ci_signal_policy

Command: `cmake -DWORK=<scratch> [-DWORKFLOWS=<dir>] [-DSELFTEST=ON|OFF] -P tests/cmake/ci_signal_policy_test.cmake`
Default WORKFLOWS: `<repo>/.github/workflows`; default SELFTEST ON. Pass line: `ci_signal_policy: OK`.
Each failure prints `ci_signal_policy: FAIL <rule> <workflow>[:<job>[:<step>]] <message>` and the script ends with
FATAL_ERROR.

| Rule | Requirement |
|---|---|
| R0 | each of windows-ci.yml, linux-ci.yml, macos-ci.yml exists and has at least one job (no vacuous pass) |
| R1 | `workflow_dispatch:` trigger; concurrency group uses `github.run_id` for workflow_dispatch and `github.ref` otherwise; cancel-in-progress is false for workflow_dispatch and true otherwise (FR-001, FR-002) |
| R2 | job-level `continue-on-error: true` only on macos-ci `compile` (FR-003, FR-004) |
| R3 | macos-ci `compile` has job-level continue-on-error, its compile step has `timeout-minutes: 20` and `continue-on-error: true`, and its cache save step has `if: always()` (FR-003) |
| R4 | no step that runs `ctest` (test steps) has continue-on-error, unless its name says "(information only)"; no ctest call has `--repeat` (FR-004, FR-008) |
| R5 | test job timeouts equal the recorded values (FR-008) |
| R6 | a slowest-tests report exists: a step whose run text contains `Slowest tests` in windows-ci test-summary, linux-ci test-summary, macos-ci core and macos-ci qt (FR-005) |
| R7 | a queue-facts step "(information only)" with continue-on-error exists in each workflow, and its job has `actions: read` at job level, or the workflow grants `actions: read` or `actions: write` at top level (macos-ci) (FR-006) |
| R8 | linux-ci has a runtime step whose name contains "(information only)" with continue-on-error, `if: ${{ !cancelled() ... }}` and the words glibc and runtime-pins (FR-007) |

Planted cases (SELFTEST): P1 macos compile job without continue-on-error -> R3; P2 cancel-in-progress `true` for
all -> R1; P3 windows-ci test step with continue-on-error -> R4; P4 linux runtime step without continue-on-error ->
R8; P5 windows-ci test timeout 90 -> R5. Each planted case must be refused with its rule, else the check fails.
