# MG-1210..1213 (group B of the Claude Code CLI experiment backend): the tool bridge library and its test programs.
# Included once from tests/qt/CMakeLists.txt (inside if(MIDIGENESIS_BUILD_QT), after the qt/test_*.cpp glob), so
# CMAKE_CURRENT_SOURCE_DIR is tests/. The library sits beside mg_real_validation in the test tree and never links into
# mg_core; MG-1215 (group C) links it into mg_real_run for `mg_real_run tool-bridge`.
add_library(mg_cli_bridge STATIC
    tools/cli_bridge/bridge_protocol.h
    tools/cli_bridge/bridge_server.h tools/cli_bridge/bridge_server.cpp
    tools/cli_bridge/bridge_host.h tools/cli_bridge/bridge_host.cpp
    tools/cli_bridge/cli_tool_census.h tools/cli_bridge/cli_tool_census.cpp
    tools/cli_bridge/cli_tool_loop.h tools/cli_bridge/cli_tool_loop.cpp)
target_include_directories(mg_cli_bridge PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/tools/cli_bridge")
target_link_libraries(mg_cli_bridge PUBLIC mg_core Qt6::Core Qt6::Network)
set_target_properties(mg_cli_bridge PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
mg_apply_flags(mg_cli_bridge)

# The bridge as a child process for the end-to-end tests: `mg_qt_tests cli_bridge_server --pipe NAME`.
mg_test_program(mg_qt_tests cli_bridge_server tools/cli_bridge/bridge_server_main.cpp)
target_link_libraries(cli_bridge_server PRIVATE mg_cli_bridge)
mg_apply_flags(cli_bridge_server)
# MG-1212: the fake Claude Code CLI (mock) that drives the real bridge: `mg_qt_tests cli_bridge_fake_claude ...`.
mg_test_program(mg_qt_tests cli_bridge_fake_claude tools/cli_bridge/bridge_fake_cli.cpp)
target_link_libraries(cli_bridge_fake_claude PRIVATE mg_cli_bridge)
mg_apply_flags(cli_bridge_fake_claude)

foreach(_t test_cli_bridge_server test_cli_bridge_host test_cli_tool_census test_cli_tool_loop)
    target_link_libraries(${_t} PRIVATE mg_cli_bridge)
    target_compile_definitions(${_t} PRIVATE MG_QT_TESTS_EXE="$<TARGET_FILE:mg_qt_tests>")
endforeach()
# The census test drives every role tool set, including registry tools from the in-app registry (mg_mcp).
target_link_libraries(test_cli_tool_census PRIVATE mg_mcp)
