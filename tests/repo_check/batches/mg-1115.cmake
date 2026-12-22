# MG-1115 (the refactor plan F43-D1): `mg_evidence reproduce --track` reads the reproduction rules from a pinned git object; no code
# opens the working-tree file. The self-test plants an opened path and one joined from pieces.
# Registered again for the pending feature after Phase 2 D3 (cf1b87619f) retired this file; the check code stayed.
mg_add_repo_check(NAME governance.r8_reproduce_rules_readers CHECK reproduce-rules-readers
    PASS_REGULAR_EXPRESSION "reproduce-rules-readers: 2 pins, [0-9]+ cite-only, 0 defects")
mg_add_repo_check(NAME governance.r8_reproduce_rules_readers_selftest CHECK reproduce-rules-readers ARGS --self-test
    PASS_REGULAR_EXPRESSION "reproduce-rules-readers self-test: OK")
# MG-1115 SC-004 (MG-993 check): the Track B runbook links a reproduction rules file that resolves; planted cases in its
# self-test; judged by its exit code (the script stops with FATAL_ERROR). Its registration in tests/governance/CMakeLists.txt was retired by cf1b87619f; the script stayed.
add_test(NAME docs.r7_track_b_runbook
         COMMAND "${CMAKE_COMMAND}" "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DROOT=${PROJECT_SOURCE_DIR}"
                 -P "${PROJECT_SOURCE_DIR}/tests/governance/portability/track_b_runbook_test.cmake")
set_tests_properties(docs.r7_track_b_runbook PROPERTIES TIMEOUT 300 LABELS docs)
