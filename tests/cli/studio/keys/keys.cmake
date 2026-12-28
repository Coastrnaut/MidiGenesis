# MG-872: studio keys list|add|remove|caps and the keys panel. Included by tests/CMakeLists.txt, so
# CMAKE_CURRENT_SOURCE_DIR is tests/. Fake keys only, an isolated credential prefix per run
# (MidiGenesis/test/keys-<random>/ring/, removed afterwards) and a scratch ledger; no network, 0 USD.
set(_mg872_dir "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/keys")

if(TARGET midigenesis_ws AND TARGET midigenesis_studio_core)
    mg_test_program(mg_core_tests r6_studio_keys_cli_check "${_mg872_dir}/keys_cli_check.cpp")
    target_link_libraries(r6_studio_keys_cli_check PRIVATE mg_studio_cli mg_core)
    if(APPLE)  # docs/lab/macos.md MAC-SEC-001: lists the scratch Keychain items
        target_link_libraries(r6_studio_keys_cli_check PRIVATE "-framework Security" "-framework CoreFoundation")
    endif()
    mg_apply_flags(r6_studio_keys_cli_check)
    # MG-4741: no default record of caps, spend and terms in a test run (a planted folder; no key is stored or read).
    mg_test_program(mg_core_tests key_record_check "${_mg872_dir}/key_record_check.cpp")
    target_link_libraries(key_record_check PRIVATE mg_core)
    mg_apply_flags(key_record_check)
    add_test(NAME cli.mg4741_key_record_guard COMMAND mg_core_tests key_record_check $<TARGET_FILE:midigenesis_ws>
             "${CMAKE_CURRENT_BINARY_DIR}/mg4741_key_record")
    set_tests_properties(cli.mg4741_key_record_guard PROPERTIES TIMEOUT 120  # judged by its exit code
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    add_test(NAME cli.r6_studio_keys COMMAND mg_core_tests r6_studio_keys_cli_check cli $<TARGET_FILE:midigenesis_ws>
             $<TARGET_FILE:midigenesis_studio_core> "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_keys/cli"
             "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_keys/transcript.txt")
    add_test(NAME cli.r6_studio_keys_redaction COMMAND mg_core_tests r6_studio_keys_cli_check redaction $<TARGET_FILE:midigenesis_ws>
             $<TARGET_FILE:midigenesis_studio_core> "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_keys/redaction"
             "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_keys/redaction-scan.json")
    # Chore C34: studio keys import --file on planted key files (fake keys, isolated prefix, scratch ledger).
    add_test(NAME cli.r6_studio_keys_import COMMAND mg_core_tests r6_studio_keys_cli_check import $<TARGET_FILE:midigenesis_ws>
             $<TARGET_FILE:midigenesis_studio_core> "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_keys/import"
             "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_keys/import-transcript.txt")
    set_tests_properties(cli.r6_studio_keys_import PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_keys_cli_check: OK import" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-4535: the same import run, named for its acceptance: no part of a key in any keys output, the ledger or the log.
    add_test(NAME backlog.mg_4535.ac02 COMMAND mg_core_tests r6_studio_keys_cli_check import $<TARGET_FILE:midigenesis_ws>
             $<TARGET_FILE:midigenesis_studio_core> "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_keys/import-4535"
             "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_keys/import-4535-transcript.txt")
    set_tests_properties(backlog.mg_4535.ac02 PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_keys_cli_check: OK import" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    set_tests_properties(cli.r6_studio_keys PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_keys_cli_check: OK cli" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    set_tests_properties(cli.r6_studio_keys_redaction PROPERTIES PASS_REGULAR_EXPRESSION "r6_studio_keys_cli_check: OK redaction" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-4060: `studio keys add` and `import` refuse what is not a Claude key (host double, vault in memory).
mg_test_program(mg_core_tests key_shape_commands_check "${_mg872_dir}/key_shape_commands_check.cpp")
target_link_libraries(key_shape_commands_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(key_shape_commands_check)
add_test(NAME backlog.mg_4060.us1_key_commands COMMAND mg_core_tests key_shape_commands_check "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_keys/shape")
set_tests_properties(backlog.mg_4060.us1_key_commands PROPERTIES PASS_REGULAR_EXPRESSION "key_shape_commands_check: OK" TIMEOUT 300)

# MG-5239: a key command that finds the key ring file in use changes nothing (host double, vault in memory; each waits 5 seconds).
mg_test_program(mg_core_tests key_ring_busy_check "${_mg872_dir}/key_ring_busy_check.cpp")
target_link_libraries(key_ring_busy_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(key_ring_busy_check)
add_test(NAME cli.mg5239_busy_key_ring COMMAND mg_core_tests key_ring_busy_check "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_keys/busy")
set_tests_properties(cli.mg5239_busy_key_ring PROPERTIES PASS_REGULAR_EXPRESSION "key_ring_busy_check: OK" TIMEOUT 300)

# MG-4756: the five commands while another program changes the same key ring (host double, vault in memory).
mg_test_program(mg_core_tests keys_race_check "${_mg872_dir}/keys_race_check.cpp")
target_link_libraries(keys_race_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(keys_race_check)
add_test(NAME backlog.mg_4756.commands COMMAND mg_core_tests keys_race_check "${CMAKE_CURRENT_BINARY_DIR}/mg_4756/commands")
set_tests_properties(backlog.mg_4756.commands PROPERTIES PASS_REGULAR_EXPRESSION "keys_race_check: OK" TIMEOUT 300)
add_test(NAME backlog.mg_4683.commands COMMAND mg_core_tests keys_race_check "${CMAKE_CURRENT_BINARY_DIR}/mg_4683/commands" lost-record)
set_tests_properties(backlog.mg_4683.commands PROPERTIES PASS_REGULAR_EXPRESSION "keys_race_check: OK" TIMEOUT 300)

# The keys panel (offscreen; fake in-memory vault and clipboard; scratch ledger).
if(MIDIGENESIS_BUILD_QT AND TARGET mg_gui)
    mg_test_program(mg_studio_tests test_r6_keys_panel "${_mg872_dir}/test_keys_panel.cpp")
    target_link_libraries(test_r6_keys_panel PRIVATE mg_core mg_gui Qt6::Test Qt6::Core Qt6::Widgets)
    set_target_properties(test_r6_keys_panel PROPERTIES AUTOMOC ON)
    mg_apply_flags(test_r6_keys_panel)
    add_test(NAME gui.r6_keys_panel COMMAND mg_studio_tests test_r6_keys_panel "${CMAKE_CURRENT_BINARY_DIR}/r6_studio_keys/panel")
    set_tests_properties(gui.r6_keys_panel PROPERTIES TIMEOUT 300 ENVIRONMENT
        "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
