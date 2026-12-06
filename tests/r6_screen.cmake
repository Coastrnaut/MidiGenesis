# MG-669 (R6-008) originality screen. Included from tests/CMakeLists.txt. Both checks are Qt-free and run in every preset
# including core-only. core.r6_screen: the report builder (midigenesis/analysis/originality_screen.h) on planted
# melodies and the opt-in bundle file originality_screen.json. mcp.r6_screen: the read-only MCP tool score.screen (links
# mg_mcp). cli.r6_studio_screen lives in tests/cli/CMakeLists.txt.
mg_test_program(mg_core_tests r6_screen_check core_standalone/r6_screen_check.cpp)
target_link_libraries(r6_screen_check PRIVATE mg_core)
mg_apply_flags(r6_screen_check)
add_test(NAME core.r6_screen COMMAND mg_core_tests r6_screen_check "${CMAKE_CURRENT_BINARY_DIR}/r6_screen_work")
set_tests_properties(core.r6_screen PROPERTIES PASS_REGULAR_EXPRESSION "r6_screen_check: OK" TIMEOUT 300)

mg_test_program(mg_core_tests r6_mcp_screen_check core_standalone/r6_mcp_screen_check.cpp)
target_link_libraries(r6_mcp_screen_check PRIVATE mg_mcp)
mg_apply_flags(r6_mcp_screen_check)
add_test(NAME mcp.r6_screen COMMAND mg_core_tests r6_mcp_screen_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(mcp.r6_screen PROPERTIES PASS_REGULAR_EXPRESSION "r6_mcp_screen_check: OK" TIMEOUT 300)
