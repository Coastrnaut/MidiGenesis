# MG-896: one consent store for the studio CLI and the studio window. Included by tests/CMakeLists.txt, so
# CMAKE_CURRENT_SOURCE_DIR is tests/. In process: the Qt ConsentStore facade and the studio CLI on in-memory songs over
# a scratch store file (offline, 0 USD, never the person's real store). Qt builds only.
if(MIDIGENESIS_BUILD_QT AND TARGET mg_qtsupport)
    mg_test_program(mg_qt_tests r6_consent_single_store "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/consent/consent_single_store.cpp")
    target_link_libraries(r6_consent_single_store PRIVATE mg_studio_cli mg_qtsupport mg_core Qt6::Core)
    mg_apply_flags(r6_consent_single_store)
    add_test(NAME cli.r6_consent_single_store COMMAND mg_qt_tests r6_consent_single_store all
             "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/provider/fixtures" "${CMAKE_CURRENT_BINARY_DIR}/r6_consent_single_store")
    set_tests_properties(cli.r6_consent_single_store PROPERTIES PASS_REGULAR_EXPRESSION "r6_consent_single_store: OK all")
    # MG-4201 (T009): 8 programs at once record consent in ONE store file, 12 rounds, as the proof run of the spec.
    add_test(NAME backlog.mg4201.ac01_programs_share_one_store COMMAND mg_qt_tests r6_consent_single_store many
             "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/provider/fixtures" "${CMAKE_CURRENT_BINARY_DIR}/mg4201_shared_store" 12)
    set_tests_properties(backlog.mg4201.ac01_programs_share_one_store PROPERTIES PASS_REGULAR_EXPRESSION "r6_consent_single_store: OK many"
                         RUN_SERIAL TRUE TIMEOUT 900)
    # The same with the wait that the studio and the command line use (the default options), not 20 seconds.
    add_test(NAME backlog.mg4201.ac01_programs_share_one_store_studio_wait COMMAND mg_qt_tests r6_consent_single_store many
             "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/provider/fixtures" "${CMAKE_CURRENT_BINARY_DIR}/mg4201_shared_store_studio_wait" 12 studio-wait)
    set_tests_properties(backlog.mg4201.ac01_programs_share_one_store_studio_wait PROPERTIES PASS_REGULAR_EXPRESSION "r6_consent_single_store: OK many"
                         RUN_SERIAL TRUE TIMEOUT 900)
    # MG-1290: the rights answer of imported material, apart from the send consent (scratch store, in-memory songs).
    mg_test_program(mg_qt_tests rights_answer_check "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/consent/rights_answer_check.cpp")
    target_link_libraries(rights_answer_check PRIVATE mg_studio_cli mg_core)
    mg_apply_flags(rights_answer_check)
    add_test(NAME backlog.mg_1290.ac01_rights_answer COMMAND mg_qt_tests rights_answer_check "${CMAKE_CURRENT_BINARY_DIR}/rights_answer_check")
    set_tests_properties(backlog.mg_1290.ac01_rights_answer PROPERTIES PASS_REGULAR_EXPRESSION "rights_answer_check: OK" TIMEOUT 300)
endif()

# MG-4218: a copied, restored, unpacked or moved song carries no consent; the released midigenesis_ws over real song
# folders and a scratch consent store, mock scope only (offline, 0 USD).
if(MIDIGENESIS_BUILD_QT AND TARGET mg_workspace_qt AND TARGET midigenesis_ws)
    mg_test_program(mg_qt_tests consent_place_check "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/consent/consent_place_check.cpp")
    target_link_libraries(consent_place_check PRIVATE mg_workspace_qt mg_core Qt6::Core)
    mg_apply_flags(consent_place_check)
    set(_mg4218_writer "")
    if(TARGET midigenesis_ws_mcp)  # SC-003: the song's writer ended during a write
        set(_mg4218_writer "$<TARGET_FILE:midigenesis_ws_mcp>")
    endif()
    add_test(NAME cli.consent_place COMMAND mg_qt_tests consent_place_check "$<TARGET_FILE:midigenesis_ws>"
             "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/provider/fixtures" "${CMAKE_CURRENT_BINARY_DIR}/consent_place" ${_mg4218_writer})
    set_tests_properties(cli.consent_place PROPERTIES PASS_REGULAR_EXPRESSION "consent_place_check: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

# MG-4365: `studio consent withdraw` of the built program on a consent place of its own; no song, no provider, no question.
if(TARGET midigenesis_ws)
    foreach(_case command_withdraws_all command_names_what_was_not_stored given_place_is_never_left many_old_entries held_file_delays_nothing)
        add_test(NAME backlog.mg_4365.${_case} COMMAND mg_core_tests mg4365_withdrawal_check ${_case}
                 "${CMAKE_CURRENT_BINARY_DIR}/mg4365_withdrawal_work" "$<TARGET_FILE:midigenesis_ws>")
        set_tests_properties(backlog.mg_4365.${_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg4365_withdrawal_check: OK ${_case}" TIMEOUT 300
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
endif()

# MG-4365: the built command line on a consent place of its own, after a withdrawal made by another program; mock only.
if(TARGET midigenesis_ws)
    foreach(_case command_line_obeys)
        add_test(NAME backlog.mg_4365.${_case} COMMAND mg_core_tests mg4365_withdrawal_check ${_case}
                 "${CMAKE_CURRENT_BINARY_DIR}/mg4365_withdrawal_work" "$<TARGET_FILE:midigenesis_ws>"
                 "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/provider/fixtures/ok.mock.json")
        set_tests_properties(backlog.mg_4365.${_case} PROPERTIES PASS_REGULAR_EXPRESSION "mg4365_withdrawal_check: OK ${_case}" TIMEOUT 300
            ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    endforeach()
endif()
