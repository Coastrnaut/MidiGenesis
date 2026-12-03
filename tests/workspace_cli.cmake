# MG-332: workspace command line (midigenesis_ws, mg_ws_cli) and the workspace-enabled MCP host (midigenesis_ws_mcp).
# Included from tests/CMakeLists.txt inside the Qt block, after workspace_lock_holder.
mg_add_qtest(mg_qt_tests test_ws_cli workspace_qt/test_ws_cli.cpp)
target_link_libraries(test_ws_cli PRIVATE mg_ws_cli)

if(Python3_EXECUTABLE)
    # Real executables: a second session (workspace_lock_holder) holds the project; reads succeed, writes exit 7; the
    # legacy Qt-free CLI reads the export; the MCP host lists song tools and refuses proposals without the grant.
    add_test(NAME workspace.ws_cli_process
        COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/ws_cli_check.py"
                $<TARGET_FILE:midigenesis_ws> $<TARGET_FILE:mg_qt_tests> --program workspace_lock_holder $<TARGET_FILE:midigenesis>
                "${CMAKE_CURRENT_BINARY_DIR}/ws_cli_process" $<TARGET_FILE:midigenesis_ws_mcp>)
    set_tests_properties(workspace.ws_cli_process PROPERTIES PASS_REGULAR_EXPRESSION "ws_cli_check: OK" RUN_SERIAL TRUE
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()

if(Python3_EXECUTABLE)
    # MG-629: album layer through the real midigenesis_ws and SQLite store (set, add-track, sequence, check, export).
    add_test(NAME workspace.album_cli
        COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/album_cli_check.py"
                $<TARGET_FILE:midigenesis_ws> "${MG_FIXTURE_DIR}/album" "${CMAKE_CURRENT_BINARY_DIR}/album_cli_process")
    set_tests_properties(workspace.album_cli PROPERTIES PASS_REGULAR_EXPRESSION "album_cli_check: OK" RUN_SERIAL TRUE
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
