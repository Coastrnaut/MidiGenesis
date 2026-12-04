# MG-654 (R6-025): CLI and MCP promote and merge. Included from tests/CMakeLists.txt.
# mcp.r6_promote_merge: Qt-free check (links mg_mcp, and through it only mg_core) of song.merge / song.promote under the
# person's launch grant; runs in every preset including core-only.
mg_test_program(mg_core_tests r6_mcp_promote_merge_check core_standalone/r6_mcp_promote_merge_check.cpp)
target_link_libraries(r6_mcp_promote_merge_check PRIVATE mg_mcp)
mg_apply_flags(r6_mcp_promote_merge_check)
add_test(NAME mcp.r6_promote_merge COMMAND mg_core_tests r6_mcp_promote_merge_check)
set_tests_properties(mcp.r6_promote_merge PROPERTIES PASS_REGULAR_EXPRESSION "r6_mcp_promote_merge_check: OK" TIMEOUT 300)

# cli.r6_ws_promote_merge: `midigenesis_ws merge|promote` in-process on real SQLite workspaces against the studio path on
# byte-identical copies, plus the real midigenesis_ws_mcp host with and without --grant-merge (Qt builds only).
if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws_mcp AND TARGET mg_ws_cli)
    mg_test_program(mg_qt_tests r6_ws_promote_merge workspace_qt/test_r6_ws_promote_merge.cpp)
    target_link_libraries(r6_ws_promote_merge PRIVATE mg_core mg_ws_cli Qt6::Test Qt6::Core)
    target_compile_definitions(r6_ws_promote_merge PRIVATE MG_WS_MCP_EXE="$<TARGET_FILE:midigenesis_ws_mcp>")
    set_target_properties(r6_ws_promote_merge PROPERTIES AUTOMOC ON)
    mg_apply_flags(r6_ws_promote_merge)
    add_dependencies(r6_ws_promote_merge midigenesis_ws_mcp)
    add_test(NAME cli.r6_ws_promote_merge COMMAND mg_qt_tests r6_ws_promote_merge)
    set_tests_properties(cli.r6_ws_promote_merge PROPERTIES RUN_SERIAL TRUE TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}\;$ENV{PATH};QT_QPA_PLATFORM=offscreen;QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
