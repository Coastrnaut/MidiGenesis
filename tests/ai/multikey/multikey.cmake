# MG-871: multi-key Claude key ring and announced key rollover. Included by tests/CMakeLists.txt, so
# CMAKE_CURRENT_SOURCE_DIR is tests/. Offline: in-process provider doubles and fake keys only, 0 USD.
set(_mg871_dir "${CMAKE_CURRENT_SOURCE_DIR}/ai/multikey")

# Qt-free checks (every preset, the core-only one included).
mg_test_program(mg_core_tests r6_multikey_check "${_mg871_dir}/multikey_check.cpp")
target_link_libraries(r6_multikey_check PRIVATE mg_core)
mg_apply_flags(r6_multikey_check)
# MG-1034: one family declaration (hard_stop: chore C32), each case its own test and TEMP folder.
mg_param_tests(FAMILY multikey NAME core.r6_multikey_@CASE@ CASES rollover caps no_resend hard_stop failure_costs terms own_key
    COMMAND mg_core_tests r6_multikey_check @CASE@ "${CMAKE_CURRENT_BINARY_DIR}/r6_multikey/@CASE@"
    PASS_REGULAR_EXPRESSION "r6_multikey_check: OK @CASE@")

# MG-5239: several writers of one key ring file lose nothing, and a run stops at a busy, older or damaged file. Starts copies of
# itself as the other programs; its own work folder, 0 sends.
mg_test_program(mg_core_tests key_ring_file_check "${_mg871_dir}/key_ring_file_check.cpp")
target_link_libraries(key_ring_file_check PRIVATE mg_core)
mg_apply_flags(key_ring_file_check)
add_test(NAME core.key_ring_file COMMAND mg_core_tests key_ring_file_check run $<TARGET_FILE:mg_core_tests>
         "${CMAKE_CURRENT_BINARY_DIR}/key_ring_file")
set_tests_properties(core.key_ring_file PROPERTIES PASS_REGULAR_EXPRESSION "key_ring_file_check: OK" TIMEOUT 600)

# MG-4756: one change to the key-ring record under its lock (vault in memory, record in the test's own folder).
mg_test_program(mg_core_tests key_ring_update_check "${_mg871_dir}/key_ring_update_check.cpp")
target_link_libraries(key_ring_update_check PRIVATE mg_core)
mg_apply_flags(key_ring_update_check)
foreach(_part update session processes)
    add_test(NAME backlog.mg_4756.${_part} COMMAND mg_core_tests key_ring_update_check ${_part} "${CMAKE_CURRENT_BINARY_DIR}/mg_4756/${_part}")
    set_tests_properties(backlog.mg_4756.${_part} PROPERTIES PASS_REGULAR_EXPRESSION "key_ring_update_check: OK ${_part}" TIMEOUT 300)
endforeach()

# MG-4683: the key store is asked before a key is stored, and only a key this call stored is taken back.
mg_test_program(mg_core_tests key_store_check "${_mg871_dir}/key_store_check.cpp")
target_link_libraries(key_store_check PRIVATE mg_core)
mg_apply_flags(key_store_check)
foreach(_part store remove race)
    add_test(NAME backlog.mg_4683.${_part} COMMAND mg_core_tests key_store_check ${_part} "${CMAKE_CURRENT_BINARY_DIR}/mg_4683/${_part}")
    set_tests_properties(backlog.mg_4683.${_part} PROPERTIES PASS_REGULAR_EXPRESSION "key_store_check: OK ${_part}" TIMEOUT 300)
endforeach()

# Planted-key scan over the ledger, the workspace journal, notices, failure texts and a portable archive (Qt: the
# credential store and the SQLite workspace).
if(MIDIGENESIS_BUILD_QT)
    mg_test_program(mg_qt_tests r6_multikey_redaction_check "${_mg871_dir}/multikey_redaction_check.cpp")
    target_link_libraries(r6_multikey_redaction_check PRIVATE mg_core mg_qtsupport mg_workspace_qt Qt6::Core Qt6::Sql)
    mg_apply_flags(r6_multikey_redaction_check)
    add_test(NAME governance.r6_multikey_redaction COMMAND mg_qt_tests r6_multikey_redaction_check
             "${CMAKE_CURRENT_BINARY_DIR}/r6_multikey/redaction")
    set_tests_properties(governance.r6_multikey_redaction PROPERTIES PASS_REGULAR_EXPRESSION "r6_multikey_redaction_check: OK"
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
