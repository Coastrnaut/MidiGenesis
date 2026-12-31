# MG-835 (plan item 259, RP-178 F7-01, F7-02, L7-04): exact CLI exit codes, test-suite honesty and end-user failure paths.
# Included by tests/CMakeLists.txt (CMAKE_CURRENT_SOURCE_DIR is tests/). Every test here is judged by its exit code:
# none sets PASS_REGULAR_EXPRESSION or WILL_FAIL.
set(_mg835 "${CMAKE_CURRENT_SOURCE_DIR}/r6/end_user_paths")
set(_mg835_work "${CMAKE_BINARY_DIR}/r6_end_user_paths")

# F7-01: the nine CLI error-path tests keep their names and check the exact code and message (exit_codes.cmake table).
foreach(_mg835_case usage_exit_code bad_preset missing_file generate_strategy_unknown_id generate_strategy_unknown_role
        generate_strategy_malformed campaign_resume_missing midi_export_usage midi_export_missing_input)
    add_test(NAME cli.${_mg835_case} COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>"
             "-DWORK=${_mg835_work}/exit_${_mg835_case}" -DCASE=${_mg835_case} -P "${_mg835}/exit_codes.cmake")
endforeach()
add_test(NAME cli.r6_exit_codes_exact COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>"
         "-DWORK=${_mg835_work}/exit_all" -P "${_mg835}/exit_codes.cmake")

# US4 AS3-AS4: SMF edge files and read-only workspace commands on an empty folder.
if(TARGET midigenesis_ws)
    add_test(NAME cli.r6_end_user_failure_paths COMMAND ${CMAKE_COMMAND} "-DCLI=$<TARGET_FILE:midigenesis>"
             "-DWS=$<TARGET_FILE:midigenesis_ws>" "-DEDGE=${_mg835}/edge" "-DWORK=${_mg835_work}/cli"
             -P "${_mg835}/end_user_cli.cmake")
    set_tests_properties(cli.r6_end_user_failure_paths PROPERTIES TIMEOUT 300)
    if(MG_QT_BIN_DIR)
        set_tests_properties(cli.r6_end_user_failure_paths PROPERTIES ENVIRONMENT
            "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endif()
endif()

# L7-04: every pass-pattern test of the configured suite has a reviewed reason (mg_repo_check test-honesty).
if(TARGET mg_repo_check)
    add_test(NAME governance.r6_test_honesty COMMAND ${CMAKE_COMMAND} "-DCTEST=${CMAKE_CTEST_COMMAND}"
             "-DBUILD_DIR=${CMAKE_BINARY_DIR}" "-DCONFIG=$<CONFIG>" "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>"
             "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${_mg835_work}/honesty" -P "${_mg835}/test_honesty.cmake")
    set_tests_properties(governance.r6_test_honesty PROPERTIES LABELS governance TIMEOUT 300)
    # MG-3774: every configured test runs with MG_NO_LIVE_CALLS=1 (set centrally in the top-level CMakeLists.txt).
    add_test(NAME governance.no_live_calls_env COMMAND ${CMAKE_COMMAND} "-DCTEST=${CMAKE_CTEST_COMMAND}"
             "-DBUILD_DIR=${CMAKE_BINARY_DIR}" "-DCONFIG=$<CONFIG>" "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>"
             "-DWORK=${_mg835_work}/no_live_calls" "-DWORKFLOWS=${PROJECT_SOURCE_DIR}/.github/workflows" -P "${PROJECT_SOURCE_DIR}/tests/governance/no_live_calls/no_live_calls.cmake")
    set_tests_properties(governance.no_live_calls_env PROPERTIES LABELS governance TIMEOUT 300)
    # MG-4365: every configured test has a consent store and studio settings of its own (set in tests/CMakeLists.txt).
    add_test(NAME governance.own_consent_store COMMAND ${CMAKE_COMMAND} "-DCTEST=${CMAKE_CTEST_COMMAND}"
             "-DBUILD_DIR=${CMAKE_BINARY_DIR}" "-DCONFIG=$<CONFIG>" "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>"
             "-DWORK=${_mg835_work}/own_consent_store" -P "${PROJECT_SOURCE_DIR}/tests/governance/own_consent_store.cmake")
    set_tests_properties(governance.own_consent_store PROPERTIES LABELS governance TIMEOUT 300)
endif()

# MG-4742: a test runner started directly, without CTest's environment, sets MG_NO_LIVE_CALLS=1 itself.
set(_mg4742_runners $<TARGET_FILE:mg_core_tests>)
foreach(_mg4742_runner mg_qt_tests mg_studio_tests)
    if(TARGET ${_mg4742_runner})
        string(APPEND _mg4742_runners "|$<TARGET_FILE:${_mg4742_runner}>")
    endif()
endforeach()
add_test(NAME core.direct_start_guard COMMAND ${CMAKE_COMMAND} "-DRUNNERS=${_mg4742_runners}"
         -P "${PROJECT_SOURCE_DIR}/tests/governance/no_live_calls/direct_start.cmake")
set_tests_properties(core.direct_start_guard PROPERTIES TIMEOUT 120)
if(MG_QT_BIN_DIR)
    set_tests_properties(core.direct_start_guard PROPERTIES ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH}")
endif()

# US4 AS1-AS2: approve then Edit > Undo, and the AI actions from the main window (offscreen, scripted, no network).
if(MIDIGENESIS_BUILD_QT AND TARGET mg_gui)
    mg_test_program(mg_studio_tests test_r6_end_user_failure_paths ${_mg835}/test_end_user_failure_paths.cpp)
    target_link_libraries(test_r6_end_user_failure_paths PRIVATE mg_core mg_gui Qt6::Test Qt6::Core Qt6::Widgets Qt6::Network)
    target_compile_definitions(test_r6_end_user_failure_paths PRIVATE MG_FIXTURE_DIR="${MG_FIXTURE_DIR}" MG_ARTIFACT_DIR="${CMAKE_BINARY_DIR}/artifacts")
    set_target_properties(test_r6_end_user_failure_paths PROPERTIES AUTOMOC ON)
    mg_apply_flags(test_r6_end_user_failure_paths)
    add_test(NAME gui.r6_end_user_failure_paths COMMAND mg_studio_tests test_r6_end_user_failure_paths)
    set_tests_properties(gui.r6_end_user_failure_paths PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
