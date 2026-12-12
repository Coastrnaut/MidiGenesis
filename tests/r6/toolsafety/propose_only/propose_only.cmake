# MG-699 (R6-115): propose-only enforcement probes. Included by tests/CMakeLists.txt, so CMAKE_CURRENT_SOURCE_DIR is
# tests/. Offline: scripted mocks only (labelled mock), 0 USD. The planted weakness lives only in this test program.
set(_mg699_dir "${CMAKE_CURRENT_SOURCE_DIR}/r6/toolsafety/propose_only")

mg_test_program(mg_core_tests r6_propose_only_probe "${_mg699_dir}/propose_only_probe.cpp")
target_link_libraries(r6_propose_only_probe PRIVATE mg_studio_cli mg_core)
mg_apply_flags(r6_propose_only_probe)
add_test(NAME core.r6_propose_only_probe COMMAND mg_core_tests r6_propose_only_probe probe)
set_tests_properties(core.r6_propose_only_probe PROPERTIES PASS_REGULAR_EXPRESSION "r6_propose_only_probe: OK probe" TIMEOUT 600)
# MG-1278: a planted builder that drops song_propose for each proposing role in turn gives propose_tool_missing.
add_test(NAME core.r6_propose_only_drop_propose COMMAND mg_core_tests r6_propose_only_probe drop-propose)
set_tests_properties(core.r6_propose_only_drop_propose PROPERTIES PASS_REGULAR_EXPRESSION "r6_propose_only_probe: OK drop-propose" TIMEOUT 600)

if(TARGET midigenesis_ws)
    add_test(NAME cli.r6_toolsafety_propose_only COMMAND mg_core_tests r6_propose_only_probe cli $<TARGET_FILE:midigenesis_ws>
             "${_mg699_dir}/propose-only.golden.json" "${CMAKE_CURRENT_BINARY_DIR}/r6_toolsafety_propose_only")
    set_tests_properties(cli.r6_toolsafety_propose_only PROPERTIES PASS_REGULAR_EXPRESSION "r6_propose_only_probe: OK cli" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
