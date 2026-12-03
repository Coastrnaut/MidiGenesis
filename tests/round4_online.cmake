# Round 4 AI-first studio: online-offer default policy (MG-585) and start screen (MG-586). Included from
# tests/CMakeLists.txt. Qt-free checks link only mg_core and run in every preset including core-only.

# MG-585: online-offer default policy (no contact before acceptance, announced fallback, no automatic switch or resend).
mg_test_program(mg_core_tests online_offer_check core_standalone/online_offer_check.cpp)
target_link_libraries(online_offer_check PRIVATE mg_core)
mg_apply_flags(online_offer_check)
add_test(NAME core.online_offer COMMAND mg_core_tests online_offer_check)
set_tests_properties(core.online_offer PROPERTIES PASS_REGULAR_EXPRESSION "online_offer_check: OK" TIMEOUT 300)

if(Python3_FOUND)
    # MG-585: the constitution and the privacy, provider and composer guides state the online-offer default.
    add_test(NAME docs.online_offer_policy COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/online_offer_docs_check.py")
    set_tests_properties(docs.online_offer_policy PROPERTIES PASS_REGULAR_EXPRESSION "online offer docs: OK" TIMEOUT 60)
endif()

if(MIDIGENESIS_BUILD_QT AND Python3_FOUND AND WIN32)
    # MG-585: the launched studio with the AI offer pending (not accepted) opens no outbound connection.
    add_test(NAME release.offline_pre_acceptance COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/offline_probe.py" pre-acceptance
             --studio $<TARGET_FILE:midigenesis_studio> --qt-bin "${MG_QT_BIN_DIR}"
             --out "${CMAKE_CURRENT_BINARY_DIR}/offline_pre_acceptance_$<CONFIG>.json")
    set_tests_properties(release.offline_pre_acceptance PROPERTIES TIMEOUT 300 RUN_SERIAL TRUE
        PASS_REGULAR_EXPRESSION "pre-acceptance: NO OUTBOUND CONNECTION")
endif()

# MG-586: start screen rules (show table, preferences, recent songs, choices, connection words, action journey).
mg_test_program(mg_core_tests shell_start_screen_check core_standalone/shell_start_screen_check.cpp)
target_link_libraries(shell_start_screen_check PRIVATE mg_core)
mg_apply_flags(shell_start_screen_check)
add_test(NAME core.shell_start_screen COMMAND mg_core_tests shell_start_screen_check)
set_tests_properties(core.shell_start_screen PROPERTIES PASS_REGULAR_EXPRESSION "shell_start_screen_check: OK" TIMEOUT 300)

# MG-586: the start screen dialog starts studio windows (offscreen); serial like the other studio suites.
if(TEST test_start_screen)
    set_tests_properties(test_start_screen PROPERTIES RUN_SERIAL TRUE TIMEOUT 300)
endif()

# Round 4 integration (follow-up of MG-586, MG-590, MG-592): the real connection wiring end to end with labelled mocks
# (scripted models list, scripted adapter behind the real factory chain, mock loopback servers on random ports).
# Starts studio windows over on-disk song workspaces: serial.
if(TEST test_ai_connection_e2e)
    set_tests_properties(test_ai_connection_e2e PROPERTIES RUN_SERIAL TRUE TIMEOUT 300)
endif()
