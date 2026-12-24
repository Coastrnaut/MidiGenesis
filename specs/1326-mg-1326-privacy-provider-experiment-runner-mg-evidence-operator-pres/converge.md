# Converge: MG-1326 (feat/group-8-evidence-tools)

Result on 24 December 2026: converged. No task was appended to tasks.md.

The job-timing code path is: tools/evidence/main.cpp:21 `main` -> tools/evidence/cli.cpp:116 `runCli` ->
tools/evidence/commands.cpp:21 `builtinCommands` -> `jobTimingCommands()` -> tools/evidence/job_timing_commands.cpp
`job-timing record` (:94), `job-timing check`, `job-timing show` (:187) -> tools/evidence/job_timing.cpp `buildRecord` (:111),
`checkTiming` (:221).

The tests all have LABELS evidence, TIMEOUT 300, and PASS_REGULAR_EXPRESSION `job timing: OK`:
- `backlog.cap_0040.ac01_job_interval_contains_provider` (program mg_evidence_job_timing_test ac01)
- `backlog.cap_0040.ac02_provider_source_distinct_when_unavailable` (the same program, case ac02)
- `backlog.cap_0040.ac03_refuse_wall_time_copied_into_provider`: cmake -P check.cmake, which runs the real mg_evidence
  binary

Abbreviations in the table:
- J = tools/evidence/job_timing.cpp
- P = tests/evidence/job_timing/test_job_timing.cpp
- K = tests/evidence/job_timing/check.cmake

| Item | Where | Test | Gap |
|------|-------|------|-----|
| FR-001 | J `JobTimer` marks, J:111 `buildRecord` | P ac01 | none (drivers adopt it through the marks file, plan line 88) |
| FR-002 | J:111 fields | P ac01 (300/1200/50/1550) | none |
| FR-003 | J:270-274 sources | P ac02; K source_mismatch | none |
| FR-004 | J:264 provider_outside_job, J:267 parts_exceed_job | K; plant span-from-queue red 3 of 3 | none |
| FR-005 | J:253-255 provider_copied | K; plant provider-copied-removed red | none |
| FR-006 | `job-timing check` (read-only, exit 0/5/7) | K | none |
| FR-007 | record fields are marks, counts and ms only | P, K | none |
| FR-008 | `show` prints `timing: not_recorded` | K | none |
| FR-009 | injected clock, planted files | P, K | none |
| FR-010 | job, attempt, other_ms; `record` refuses a duplicate | K duplicate | none |
| FR-011 | `show` table (`-` plus source, `refused: <reason>`) | K | none |
| SC-001..005 | as above | cap_0040 3/3 Passed (testA2); plant unavailable-filled-with-job red | none |

End-to-end check (brief rule 3b): ac03 runs `record`, `check` and `show` through the real binary. `record` appends whole
lines or nothing, and a second record of the same attempt is refused `duplicate`, so nothing is written twice.

Named and out of scope (plan line 93): the paid-run client, which writes the marks file, needs a new id.

Constitution: core untouched, no network, every change has a test.
