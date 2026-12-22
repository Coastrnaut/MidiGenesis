# Merge faults of the 2026-12-22 re-check (MG-4155, MG-4156, MG-4120, MG-4109). Qt-free checks in every preset; planted versions only.

# MG-4155: a draft that locks a track, note, chord or section can be merged; the lock is named as left out (lock_not_merged).
mg_test_program(mg_core_tests mg4155_draft_lock_merge_check core_standalone/mg4155_draft_lock_merge_check.cpp)
target_link_libraries(mg4155_draft_lock_merge_check PRIVATE mg_core)
mg_apply_flags(mg4155_draft_lock_merge_check)
add_test(NAME ws.mg4155_draft_lock_merge COMMAND mg_core_tests mg4155_draft_lock_merge_check)
set_tests_properties(ws.mg4155_draft_lock_merge PROPERTIES PASS_REGULAR_EXPRESSION "mg4155_draft_lock_merge_check: OK" TIMEOUT 300)
if(TARGET mg_mcp)
    mg_test_program(mg_core_tests mg4155_draft_lock_mcp_check core_standalone/mg4155_draft_lock_mcp_check.cpp)
    target_link_libraries(mg4155_draft_lock_mcp_check PRIVATE mg_mcp)
    mg_apply_flags(mg4155_draft_lock_mcp_check)
    add_test(NAME ws.mg4155_draft_lock_mcp COMMAND mg_core_tests mg4155_draft_lock_mcp_check)
    set_tests_properties(ws.mg4155_draft_lock_mcp PROPERTIES PASS_REGULAR_EXPRESSION "mg4155_draft_lock_mcp_check: OK" TIMEOUT 300)
endif()
