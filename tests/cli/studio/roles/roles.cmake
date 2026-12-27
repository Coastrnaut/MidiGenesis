# MG-688: role task and proposal commands. Included by tests/CMakeLists.txt, so CMAKE_CURRENT_SOURCE_DIR is
# tests/. Offline: the in-process mock provider only (labelled mock), 0 outbound connections, 0 USD.
set(_mg688_dir "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/roles")

# Qt-free in-process checks (in-memory workspaces served per --project name).
mg_test_program(mg_core_tests r6_studio_roles_check "${_mg688_dir}/roles_check.cpp")
target_link_libraries(r6_studio_roles_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(r6_studio_roles_check)
add_test(NAME core.r6_studio_role_run COMMAND mg_core_tests r6_studio_roles_check role_run "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_roles")
set_tests_properties(core.r6_studio_role_run PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_roles_check: OK role_run")
# MG-1365 FR-004 (CAP-0079 AC-3): the role run's output budget and the tool-call minimum (scripted usage, mock only).
add_test(NAME backlog.cap_0079.ac03_set_role_call_token_limit_budget
         COMMAND mg_core_tests r6_studio_roles_check output_budget "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_roles_budget")
set_tests_properties(backlog.cap_0079.ac03_set_role_call_token_limit_budget PROPERTIES
    PASS_REGULAR_EXPRESSION "r6_studio_roles_check: OK output_budget" TIMEOUT 300)
# MG-4822: the role run's requests, counted at the provider, against its call limit and its reservations (mock only).
add_test(NAME backlog.mg_4822.ac01_role_run_names_its_call_limit
         COMMAND mg_core_tests r6_studio_roles_check call_limit "${CMAKE_CURRENT_BINARY_DIR}/mg4822_call_limit")
set_tests_properties(backlog.mg_4822.ac01_role_run_names_its_call_limit PROPERTIES
    PASS_REGULAR_EXPRESSION "r6_studio_roles_check: OK call_limit" TIMEOUT 300)
add_test(NAME core.r6_studio_proposal_accept COMMAND mg_core_tests r6_studio_roles_check proposal_accept "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_roles")
set_tests_properties(core.r6_studio_proposal_accept PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_roles_check: OK proposal_accept")
# MG-1319 (CAP-0033 AC-1): the dry run's price is the real run's first reservation, with 0 requests dispatched.
add_test(NAME backlog.cap_0033.ac01_price_dry_run_role_call_real_limit
         COMMAND mg_core_tests r6_studio_roles_check dry_run_price "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_roles_price")
set_tests_properties(backlog.cap_0033.ac01_price_dry_run_role_call_real_limit PROPERTIES
    PASS_REGULAR_EXPRESSION "r6_studio_roles_check: OK dry_run_price" TIMEOUT 600)
# MG-1348 (CAP-0062 AC-1): the dry run's worst case of the whole role run uses the role's limits and keeps the upper-bound line.
add_test(NAME backlog.cap_0062.ac01_price_role_call_real_limit_dry_run
         COMMAND mg_core_tests r6_studio_roles_check worst_case "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_roles_worst")
set_tests_properties(backlog.cap_0062.ac01_price_role_call_real_limit_dry_run PROPERTIES
    PASS_REGULAR_EXPRESSION "r6_studio_roles_check: OK worst_case" TIMEOUT 600)
# MG-2169 (CAP-0534 AC-2): an older proposal is merged into the newer song only with --merge-stale; overlaps are refused.
add_test(NAME backlog.cap_0534.ac02_stale_proposal_merged_when_asked
         COMMAND mg_core_tests r6_studio_roles_check merge_stale "${CMAKE_CURRENT_BINARY_DIR}/backlog_cap_0534_merge_stale")
set_tests_properties(backlog.cap_0534.ac02_stale_proposal_merged_when_asked PROPERTIES
    PASS_REGULAR_EXPRESSION "r6_studio_roles_check: OK merge_stale")

# MG-4170: a replay of a recorded role session stops when a tool returned something else, and says why.
mg_test_program(mg_core_tests mg4170_replay_tool_results_check "${_mg688_dir}/replay_tool_results_check.cpp")
target_link_libraries(mg4170_replay_tool_results_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(mg4170_replay_tool_results_check)
add_test(NAME core.mg4170_replay_tool_results COMMAND mg_core_tests mg4170_replay_tool_results_check "${CMAKE_CURRENT_BINARY_DIR}/mg4170_replay_tool_results")
set_tests_properties(core.mg4170_replay_tool_results PROPERTIES PASS_REGULAR_EXPRESSION "mg4170_replay_tool_results_check: OK")

# MG-2588: every propose command of the catalogue leaves the song unchanged; a role's tools are fixed first.
mg_test_program(mg_core_tests propose_only_check "${_mg688_dir}/propose_only_check.cpp")
target_link_libraries(propose_only_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(propose_only_check)
add_test(NAME backlog.r8_315.ac01 COMMAND mg_core_tests propose_only_check catalogue "${CMAKE_CURRENT_BINARY_DIR}/propose_only")
set_tests_properties(backlog.r8_315.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "propose_only_check: OK catalogue")
add_test(NAME backlog.r8_315.ac02 COMMAND mg_core_tests propose_only_check fixed)
set_tests_properties(backlog.r8_315.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "propose_only_check: OK fixed")

# Through midigenesis_ws on a temporary project directory (the quickstart).
if(TARGET midigenesis_ws)
    add_test(NAME cli.r6_studio_roles COMMAND mg_core_tests r6_studio_roles_check cli $<TARGET_FILE:midigenesis_ws>
             "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_roles_cli" "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_roles_transcript.txt")
    set_tests_properties(cli.r6_studio_roles PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_roles_check: OK cli" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-4150: `studio role run --branch` reads the draft and names what it read; an unknown branch is refused before any
# provider call; a proposing role on a draft says first that it can stage nothing. Mock provider only, 0 USD.
mg_test_program(mg_core_tests role_draft_check "${_mg688_dir}/role_draft_check.cpp")
target_link_libraries(role_draft_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(role_draft_check)
foreach(_mode draft read unknown note)
    add_test(NAME cli.studio.role_draft_${_mode} COMMAND mg_core_tests role_draft_check ${_mode} "${CMAKE_CURRENT_BINARY_DIR}/role_draft"
             "${MG_FIXTURE_DIR}/album_stage/planted")
    set_tests_properties(cli.studio.role_draft_${_mode} PROPERTIES PASS_REGULAR_EXPRESSION "role_draft_check: OK ${_mode}" TIMEOUT 600)
endforeach()
