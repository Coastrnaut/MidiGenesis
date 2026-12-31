# Full-song revision loop as a product route (research mismatch item 12; MG-375 workflow, MG-374 critique/revision loop).
# Included from tests/CMakeLists.txt. The Qt-free check links mg_mcp (and through it only mg_core) and runs in every
# preset including core-only: a requested song through the offline workflow and the MCP song tool song.compose_draft
# (grant, strict input, draft branches only, main unchanged, no provider). The process test drives the real
# `midigenesis_ws compose` verb over the SQLite workspace store (Qt builds only).

mg_test_program(mg_core_tests compose_route_check core_standalone/compose_route_check.cpp)
target_link_libraries(compose_route_check PRIVATE mg_mcp)
mg_apply_flags(compose_route_check)
mg_test_program(mg_core_tests compose_stop_tool_check core_standalone/compose_stop_tool_check.cpp)  # tests: backlog.mg_3028.tool_*
target_link_libraries(compose_stop_tool_check PRIVATE mg_mcp)
mg_apply_flags(compose_stop_tool_check)
add_test(NAME core.revision_route_compose COMMAND mg_core_tests compose_route_check)
set_tests_properties(core.revision_route_compose PROPERTIES PASS_REGULAR_EXPRESSION "compose_route_check: OK" TIMEOUT 600)

# MG-3830: song.compose_draft with drums_follow_parts composes the command's song.
mg_test_program(mg_core_tests drums_follow_parts_tool_check core_standalone/drums_follow_parts_tool_check.cpp)
target_link_libraries(drums_follow_parts_tool_check PRIVATE mg_mcp)
mg_apply_flags(drums_follow_parts_tool_check)
add_test(NAME backlog.cap_0477c.drums_follow_parts_routes COMMAND mg_core_tests drums_follow_parts_tool_check)
set_tests_properties(backlog.cap_0477c.drums_follow_parts_routes PROPERTIES
    PASS_REGULAR_EXPRESSION "drums_follow_parts_tool_check: OK" TIMEOUT 600)

if(MIDIGENESIS_BUILD_QT)
    mg_r7_converted_test(
        NAME workspace.ws_compose_cli
        PROGRAM compose_cli_check RUNNER mg_core_tests
        SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/scripts/compose_cli_check.cpp"
        SUBJECT_HEADERS
        SUBJECT_LIBS mg_ws_cli mg_workspace_qt
        ALLOW_INCLUDES
        ALLOW_LINKS
        OLD_HARNESS tests/scripts/compose_cli_check.py)
    add_test(NAME workspace.ws_compose_cli
        COMMAND mg_core_tests compose_cli_check
                $<TARGET_FILE:midigenesis_ws> "${CMAKE_CURRENT_BINARY_DIR}/ws_compose_cli")
    set_tests_properties(workspace.ws_compose_cli PROPERTIES PASS_REGULAR_EXPRESSION "compose_cli_check: OK" TIMEOUT 600
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
    # MG-1399: a song composed from a brief is named after the brief.
    add_test(NAME cli.compose.title_from_brief COMMAND ${CMAKE_COMMAND} "-DWS=$<TARGET_FILE:midigenesis_ws>"
             "-DDIR=${CMAKE_CURRENT_BINARY_DIR}/compose_title" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/compose_title_from_brief.cmake")
    set_tests_properties(cli.compose.title_from_brief PROPERTIES TIMEOUT 900
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
# MG-3028, MG-3020: the compose tool stopped by a cancel or its time limit, and the host's read-ahead for the cancel.
foreach(_mode input cancel whole limit)
    add_test(NAME backlog.mg_3028.tool_${_mode} COMMAND mg_core_tests compose_stop_tool_check ${_mode})
    set_tests_properties(backlog.mg_3028.tool_${_mode} PROPERTIES PASS_REGULAR_EXPRESSION "compose_stop_tool_check: OK ${_mode}" TIMEOUT 600)
endforeach()
