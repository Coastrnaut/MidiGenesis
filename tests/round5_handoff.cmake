# Round 5 integration and reconciliation (MG-643). Included from tests/CMakeLists.txt. Offline, text-only (no Qt), so
# they run in every preset; the docs.* and governance.* prefixes keep them in the Release suite only.
if(Python3_EXECUTABLE)
    # Round 5 handoff (docs/lab/engineering/rounds/round5/handoff.md) against the live ledger: every Round 5 ID once with an allowed status,
    # "pass" only when the ledger records pass, owner holds, resume and prompt blocks, cited paths, privacy;
    # negative self-test with one injected defect per rule.
    add_test(NAME docs.round5_handoff COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round5_handoff_check.py")
    set_tests_properties(docs.round5_handoff PROPERTIES PASS_REGULAR_EXPRESSION "round5 handoff: OK" TIMEOUT 120)
    add_test(NAME docs.round5_handoff_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/round5_handoff_check.py" --self-test)
    set_tests_properties(docs.round5_handoff_negative PROPERTIES
        PASS_REGULAR_EXPRESSION "round5 handoff selftest: all [0-9]+ defects detected" TIMEOUT 120)
    # Round 5 summary of the final reconciliation (643-ID synthetic repositories: incomplete while Round 5 records are
    # pending, complete once they pass, owner checks never counted as passed, R13, Round 4 summary stops at MG-611).
    add_test(NAME governance.final_reconcile_round5_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_final_reconcile_round5.py")
    set_tests_properties(governance.final_reconcile_round5_negative PROPERTIES TIMEOUT 900)
endif()
