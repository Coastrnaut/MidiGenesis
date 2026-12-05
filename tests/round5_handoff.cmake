# Round 5 integration and reconciliation (MG-643). Included from tests/CMakeLists.txt. Offline, text-only (no Qt), so
# they run in every preset; the docs.* and governance.* prefixes keep them in the Release suite only.
if(Python3_EXECUTABLE)
    # MG-643 docs.round5_handoff(_negative): mg_repo_check round5-handoff, tests/repo_check/batches/r6-275.cmake (MG-851).
    # MG-867 (R6-291): the Round 5 summary of the final reconciliation is retired; last verdicts in docs/lab/engineering/rounds/round6/retired-checks.md.
endif()
