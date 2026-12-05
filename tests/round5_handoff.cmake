# Round 5 integration and reconciliation (MG-643). Included from tests/CMakeLists.txt. Offline, text-only (no Qt), so
# they run in every preset; the docs.* and governance.* prefixes keep them in the Release suite only.
if(Python3_EXECUTABLE)
    # MG-643 docs.round5_handoff(_negative): mg_repo_check round5-handoff, tests/repo_check/batches/r6-275.cmake (MG-851).
    # Round 5 summary of the final reconciliation (643-ID synthetic repositories: incomplete while Round 5 records are
    # pending, complete once they pass, owner checks never counted as passed, R13, Round 4 summary stops at MG-611).
    add_test(NAME governance.final_reconcile_round5_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_final_reconcile_round5.py")
    set_tests_properties(governance.final_reconcile_round5_negative PROPERTIES TIMEOUT 900)
endif()
