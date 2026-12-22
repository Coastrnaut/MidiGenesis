# MG-685: provider, consent and budget studio commands. Included by tests/CMakeLists.txt, so
# CMAKE_CURRENT_SOURCE_DIR is tests/. Offline: in-process mock and replay only, 0 USD.
set(_mg685_dir "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/provider")
set(_mg685_fx "${_mg685_dir}/fixtures")

# Qt-free in-process checks (every preset, the core-only one included).
mg_test_program(mg_core_tests r6_studio_provider_check "${_mg685_dir}/studio_provider_check.cpp")
target_link_libraries(r6_studio_provider_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(r6_studio_provider_check)
foreach(_m IN ITEMS select consent_flag no_fallback categories)
    if(_m STREQUAL "select")
        set(_name core.r6_studio_provider_select)
    elseif(_m STREQUAL "categories")
        set(_name core.studio_mock_categories)  # MG-1281 (no round wording: no_round_wording ratchet)
    else()
        set(_name core.r6_studio_${_m})
    endif()
    add_test(NAME ${_name} COMMAND mg_core_tests r6_studio_provider_check ${_m} "${_mg685_fx}"
             "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_provider")
    set_tests_properties(${_name} PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_provider_check: OK ${_m}")
endforeach()

# Through midigenesis_ws; the census watches every process with mg_repo_check offline-probe (MG-857).
if(TARGET midigenesis_ws AND TARGET mg_repo_check)
    mg_test_program(mg_core_tests r6_studio_provider_cli_check "${_mg685_dir}/provider_cli_check.cpp")
    target_link_libraries(r6_studio_provider_cli_check PRIVATE mg_studio_cli mg_core)
    mg_apply_flags(r6_studio_provider_cli_check)
    add_test(NAME cli.r6_studio_provider COMMAND mg_core_tests r6_studio_provider_cli_check cli $<TARGET_FILE:midigenesis_ws> "${_mg685_fx}"
             "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_provider_cli" "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_provider_transcript.txt")
    add_test(NAME cli.r6_studio_provider_state_census COMMAND mg_core_tests r6_studio_provider_cli_check census $<TARGET_FILE:midigenesis_ws>
             $<TARGET_FILE:mg_repo_check> "${_mg685_fx}" "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_provider_census")
    set_tests_properties(cli.r6_studio_provider PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_provider_cli_check: OK cli" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # The census attributes rows by owner pid (the watched process and its children), so parallel tests do not disturb it.
    set_tests_properties(cli.r6_studio_provider_state_census PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_provider_cli_check: OK census"
        TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-1260: budget show lists the spend of proposals refused as stale or locked, per session (charged mock role runs).
mg_test_program(mg_core_tests studio_budget_refused_proposals_check "${_mg685_dir}/refused_proposals_check.cpp")
target_link_libraries(studio_budget_refused_proposals_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(studio_budget_refused_proposals_check)
add_test(NAME core.studio_budget_refused_proposals COMMAND mg_core_tests studio_budget_refused_proposals_check
         "${CMAKE_CURRENT_BINARY_DIR}/studio_budget_refused_proposals")
set_tests_properties(core.studio_budget_refused_proposals PROPERTIES PASS_REGULAR_EXPRESSION "studio_budget_refused_proposals_check: OK" TIMEOUT 300)

# MG-2529: budget set guards, budget check --calls (plan eligibility), budget uncertainty and budget breaker-reset.
mg_test_program(mg_core_tests budget_uncertainty_check "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/budget_uncertainty/budget_uncertainty_check.cpp")
target_link_libraries(budget_uncertainty_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(budget_uncertainty_check)
add_test(NAME cli.r8_256_budget_uncertainty COMMAND mg_core_tests budget_uncertainty_check)
set_tests_properties(cli.r8_256_budget_uncertainty PROPERTIES PASS_REGULAR_EXPRESSION "budget_uncertainty_check: OK" TIMEOUT 300)

# MG-2725: budget verify checks uncertain calls against stored proof and holds the rest (sends nothing).
mg_test_program(mg_core_tests budget_verify_check "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/budget_verify/budget_verify_check.cpp")
target_link_libraries(budget_verify_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(budget_verify_check)
add_test(NAME cli.r8_452_budget_verify COMMAND mg_core_tests budget_verify_check)
set_tests_properties(cli.r8_452_budget_verify PROPERTIES PASS_REGULAR_EXPRESSION "budget_verify_check: OK" TIMEOUT 300)

# MG-2518: handoff show lists a session's approved handoffs (reads only, sends nothing).
mg_test_program(mg_core_tests handoff_show_check "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/handoff_show/handoff_show_check.cpp")
target_link_libraries(handoff_show_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(handoff_show_check)
add_test(NAME cli.r8_245_handoff_show COMMAND mg_core_tests handoff_show_check)
set_tests_properties(cli.r8_245_handoff_show PROPERTIES PASS_REGULAR_EXPRESSION "handoff_show_check: OK" TIMEOUT 300)
