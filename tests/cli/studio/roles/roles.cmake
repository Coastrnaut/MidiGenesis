# MG-688 (R6-065): role task and proposal commands. Included by tests/CMakeLists.txt, so CMAKE_CURRENT_SOURCE_DIR is
# tests/. Offline: the in-process mock provider only (labelled mock), 0 outbound connections, 0 USD.
set(_mg688_dir "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/roles")

# Qt-free in-process checks (in-memory workspaces served per --project name).
mg_test_program(mg_core_tests r6_studio_roles_check "${_mg688_dir}/roles_check.cpp")
target_link_libraries(r6_studio_roles_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(r6_studio_roles_check)
add_test(NAME core.r6_studio_role_run COMMAND mg_core_tests r6_studio_roles_check role_run "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_roles")
set_tests_properties(core.r6_studio_role_run PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_roles_check: OK role_run")
add_test(NAME core.r6_studio_proposal_accept COMMAND mg_core_tests r6_studio_roles_check proposal_accept "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_roles")
set_tests_properties(core.r6_studio_proposal_accept PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_roles_check: OK proposal_accept")
# MG-2169 (CAP-0534 AC-2): an older proposal is merged into the newer song only with --merge-stale; overlaps are refused.
add_test(NAME backlog.cap_0534.ac02_stale_proposal_merged_when_asked
         COMMAND mg_core_tests r6_studio_roles_check merge_stale "${CMAKE_CURRENT_BINARY_DIR}/backlog_cap_0534_merge_stale")
set_tests_properties(backlog.cap_0534.ac02_stale_proposal_merged_when_asked PROPERTIES
    PASS_REGULAR_EXPRESSION "r6_studio_roles_check: OK merge_stale")

# Through midigenesis_ws on a temporary project directory (the quickstart).
if(TARGET midigenesis_ws)
    add_test(NAME cli.r6_studio_roles COMMAND mg_core_tests r6_studio_roles_check cli $<TARGET_FILE:midigenesis_ws>
             "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_roles_cli" "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_roles_transcript.txt")
    set_tests_properties(cli.r6_studio_roles PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_roles_check: OK cli" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
