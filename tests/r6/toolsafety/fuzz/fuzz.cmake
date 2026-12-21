# MG-698: property-based schema fuzzing with an independent oracle. Included by tests/CMakeLists.txt, so
# CMAKE_CURRENT_SOURCE_DIR is tests/. Offline: in process, scripted mock only, 0 USD. The planted validator lives only in
# this test program.
set(_mg698_dir "${CMAKE_CURRENT_SOURCE_DIR}/r6/toolsafety/fuzz")

mg_test_program(mg_core_tests r6_schema_fuzz_check "${_mg698_dir}/fuzz_check.cpp")
target_link_libraries(r6_schema_fuzz_check PRIVATE mg_studio_cli mg_core)
mg_apply_flags(r6_schema_fuzz_check)
add_test(NAME core.r6_schema_fuzz COMMAND mg_core_tests r6_schema_fuzz_check fuzz)
set_tests_properties(core.r6_schema_fuzz PROPERTIES PASS_REGULAR_EXPRESSION "r6_schema_fuzz_check: OK fuzz" TIMEOUT 900)
add_test(NAME governance.r6_fuzz_oracle_selftest COMMAND mg_core_tests r6_schema_fuzz_check oracle_selftest "${_mg698_dir}/oracle-selftest.json")
set_tests_properties(governance.r6_fuzz_oracle_selftest PROPERTIES PASS_REGULAR_EXPRESSION "r6_schema_fuzz_check: OK oracle_selftest" TIMEOUT 300)
# MG-2141 (CAP-0514 AC-2): the fuzz ends without a stack overflow, because the oracle's parser bounds its nesting depth.
add_test(NAME backlog.cap_0514b.ac01_tool_safety_fuzz_bounded_depth COMMAND mg_core_tests r6_schema_fuzz_check depth)
set_tests_properties(backlog.cap_0514b.ac01_tool_safety_fuzz_bounded_depth PROPERTIES
    PASS_REGULAR_EXPRESSION "r6_schema_fuzz_check: OK depth" TIMEOUT 900)

if(TARGET midigenesis_ws)
    add_test(NAME cli.r6_toolsafety_fuzz COMMAND mg_core_tests r6_schema_fuzz_check cli $<TARGET_FILE:midigenesis_ws>
             "${_mg698_dir}/fuzz-summary.golden.json" "${CMAKE_CURRENT_BINARY_DIR}/r6_toolsafety_fuzz")
    set_tests_properties(cli.r6_toolsafety_fuzz PROPERTIES PASS_REGULAR_EXPRESSION "r6_schema_fuzz_check: OK cli" TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
