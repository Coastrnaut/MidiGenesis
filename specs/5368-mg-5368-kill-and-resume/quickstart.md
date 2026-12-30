# Quickstart: MG-5368

1. Build `mg_core_tests`, `mg_evidence`, `mg_evidence_poll`, `mg_repo_check`, `midigenesis`.
2. `ctest -R "^evidence\.run_all_stopped_"`: CTest reports 3 tests, all pass. Made-up folders only.
3. Look at the three times. A test over 10 s is taken out of `MG_GATE_JOINED_TESTS` (tests/gate_scope.cmake) and keeps a log of its own.
4. The other resume tests still pass: `ctest -R "^evidence\.(run_all_resume_|r7_run_all$)"` reports 4 tests.

There is no red run: the program isn't changed (research R7). A red test on today's program is a finding for the lead.
