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
    # MG-1290: the rights answer of imported material, apart from the send consent (scratch store, in-memory songs).
    mg_test_program(mg_qt_tests rights_answer_check "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/consent/rights_answer_check.cpp")
    target_link_libraries(rights_answer_check PRIVATE mg_studio_cli mg_core)
    mg_apply_flags(rights_answer_check)
    add_test(NAME backlog.mg_1290.ac01_rights_answer COMMAND mg_qt_tests rights_answer_check "${CMAKE_CURRENT_BINARY_DIR}/rights_answer_check")
    set_tests_properties(backlog.mg_1290.ac01_rights_answer PROPERTIES PASS_REGULAR_EXPRESSION "rights_answer_check: OK" TIMEOUT 300)
endif()
