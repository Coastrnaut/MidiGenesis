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
    # MG-4201: 8 programs at once record consent in ONE store file, 2 rounds here. The proof run of the spec takes 12:
    #   mg_qt_tests r6_consent_single_store many <fixtures> <scratch> 12
    add_test(NAME backlog.mg4201.ac01_programs_share_one_store COMMAND mg_qt_tests r6_consent_single_store many
             "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/provider/fixtures" "${CMAKE_CURRENT_BINARY_DIR}/mg4201_shared_store")
    set_tests_properties(backlog.mg4201.ac01_programs_share_one_store PROPERTIES PASS_REGULAR_EXPRESSION "r6_consent_single_store: OK many"
                         RUN_SERIAL TRUE TIMEOUT 300)
endif()
