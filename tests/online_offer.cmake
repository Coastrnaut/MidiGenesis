# AI-first studio: online-offer default policy (MG-585) and start screen (MG-586). Included from
# tests/CMakeLists.txt. Qt-free checks link only mg_core and run in every preset including core-only.

# MG-585: online-offer default policy (no contact before acceptance, announced fallback, no automatic switch or resend).
mg_test_program(mg_core_tests online_offer_check core_standalone/online_offer_check.cpp)
target_link_libraries(online_offer_check PRIVATE mg_core)
mg_apply_flags(online_offer_check)
add_test(NAME core.online_offer COMMAND mg_core_tests online_offer_check)
set_tests_properties(core.online_offer PROPERTIES PASS_REGULAR_EXPRESSION "online_offer_check: OK" TIMEOUT 300)

# MG-1291: another recipient or model is shown before its first request; the cloud is offered, never used by itself.
mg_test_program(mg_core_tests mg1291_disclosure_offer_check core_standalone/mg1291_disclosure_offer_check.cpp)
target_link_libraries(mg1291_disclosure_offer_check PRIVATE mg_core)
mg_apply_flags(mg1291_disclosure_offer_check)
add_test(NAME backlog.mg_1291.ac01_switch_disclosure_cloud_offer COMMAND mg_core_tests mg1291_disclosure_offer_check)
set_tests_properties(backlog.mg_1291.ac01_switch_disclosure_cloud_offer PROPERTIES PASS_REGULAR_EXPRESSION "mg1291_disclosure_offer_check: OK" TIMEOUT 300)

# MG-585: docs.online_offer_policy moved to tests/repo_check/batches/r6-277.cmake (mg_repo_check online-offer-docs,
# MG-853).

# MG-585 release.offline_pre_acceptance: mg_repo_check offline-probe pre-acceptance, tests/repo_check/batches/r6-282.cmake (MG-857).

# MG-586: start screen rules (show table, preferences, recent songs, choices, connection words, action journey).
mg_test_program(mg_core_tests shell_start_screen_check core_standalone/shell_start_screen_check.cpp)
target_link_libraries(shell_start_screen_check PRIVATE mg_core)
mg_apply_flags(shell_start_screen_check)
add_test(NAME core.shell_start_screen COMMAND mg_core_tests shell_start_screen_check)
set_tests_properties(core.shell_start_screen PROPERTIES PASS_REGULAR_EXPRESSION "shell_start_screen_check: OK" TIMEOUT 300)

# MG-586: the start screen dialog starts studio windows (offscreen).
if(TEST test_start_screen)
    set_tests_properties(test_start_screen PROPERTIES TIMEOUT 300)
endif()

# AI-first integration (follow-up of MG-586, MG-590, MG-592): the real connection wiring end to end with labelled mocks
# (scripted models list, scripted adapter behind the real factory chain, mock loopback servers on random ports).
# Starts studio windows over on-disk song workspaces.
if(TEST test_ai_connection_e2e)
    set_tests_properties(test_ai_connection_e2e PROPERTIES TIMEOUT 300)
    # MG-1359 (CAP-0073 AC-1): the song description goes to the model on this computer unless the person chooses Claude.
    add_test(NAME backlog.cap_0073.ac01_route_free_text_request_local_model_ COMMAND mg_studio_tests test_ai_connection_e2e freeTextLocalFirst)
    # MG-1303 (CAP-0017): a key without models keeps its window; 402 and 529 say what to do; Claude Code is read before it is on.
    add_test(NAME backlog.cap_0017.ac01_show_key_without_model_access_key_pr COMMAND mg_studio_tests test_ai_connection_e2e keyWithoutModelsKeepsTheWindow)
    add_test(NAME backlog.cap_0017.ac02_show_remedy_provider_error_type COMMAND mg_studio_tests test_verb_reply_kept billingAndOverloadSayWhatToDo)
    add_test(NAME backlog.cap_0017.ac03_show_target_workspace_command_before COMMAND mg_studio_tests test_cli_send_preview turnedOnAfterItsSummary)
    # MG-1302 (CAP-0016): a key that is kept until the window closes: the window, a restart, and the person's yes for a stored key.
    add_test(NAME backlog.cap_0016.ac01_session_key_in_the_window COMMAND mg_studio_tests test_ai_connection_e2e sessionOnlyKeyUntilTheWindowCloses)
    set_tests_properties(backlog.cap_0016.ac01_session_key_in_the_window backlog.cap_0073.ac01_route_free_text_request_local_model_ backlog.cap_0017.ac01_show_key_without_model_access_key_pr
        backlog.cap_0017.ac02_show_remedy_provider_error_type backlog.cap_0017.ac03_show_target_workspace_command_before PROPERTIES TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
