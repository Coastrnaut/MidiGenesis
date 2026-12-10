# Quickstart: MG-1083c1

From the slot root, through the tokens:

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b
   cmake --build --preset agent-ninja-release -j 8 & call exit %^errorlevel%"`
2. Tests: same wrapper with `-DPOOL=test` and `ctest --preset agent-ninja-release -R "^^evidence\.r7_op_" -j 8
   --timeout 900` (the oracle export setup test runs as the fixture).

Expected: `r7_op_plan: OK`, `r7_op_transcript: OK`, `r7_op_replay: OK`, `r7_op_new_experiment: OK`.
Evidence: evidence/op_check.assertion-map.md, evidence/old-run.txt, evidence/new-run.txt, evidence/mutation-run.cmake,
evidence/mutation-log.txt, evidence/root-compare.txt.

## Run record (2026-12-10)

Old side (evidence/old-run.txt): 4/4 Python tests passed. New side (evidence/new-run.txt): 4/4 passed. Root
comparison (evidence/root-compare.txt): 21/21 files equal. Mutation runs (evidence/mutation-log*.txt): 52/52 old/new
verdict pairs agree. Targeted run (evidence/targeted.txt, 406 tests at -j 8, `^(governance|docs)\.` and
`^evidence\.r7_op_`): 401 passed. Four failures are on the brief's known list (r6_evidence_build_record,
r8_dispositions, r8_spec_readers, r8_loc_census). The fifth, governance.r8_python_census, had one defect: T009 consumers
lacked tests/r6/r7/op_harness.cpp. That is fixed in the reconciliation record, and the census rerun waits for the lead's
"builds resume" (builds and tests paused 2026-12-10 for process-start failures under load; further ctest runs use -j 4).

Census rerun 2026-12-10 after "builds resume" (test token, `-j 4`): governance.r8_python_census, its selftest,
governance.r6_no_python_tooling, its selftest and mg_core_tests r6_journal_kill_points all passed (5/5, appended to
evidence/targeted.txt). T014 complete.
