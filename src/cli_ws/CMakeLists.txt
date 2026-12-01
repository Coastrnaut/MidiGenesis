# MG-332: workspace-enabled command line (ADR R3-0001: workspace access from the command line and MCP is a separate
# target because the storage adapter needs Qt Core + Qt Sql). The legacy Qt-free `midigenesis` and `midigenesis_mcp`
# targets are not changed. No Qt Network, no Widgets, no provider code.
add_library(mg_ws_cli STATIC ws_cli.cpp ws_cli.h)
target_include_directories(mg_ws_cli PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(mg_ws_cli PUBLIC mg_core mg_workspace_qt)
mg_apply_flags(mg_ws_cli)

add_executable(midigenesis_ws main.cpp)
target_link_libraries(midigenesis_ws PRIVATE mg_ws_cli)
mg_apply_flags(midigenesis_ws)

# Workspace-enabled MCP host: the MG-331 song tools bound to one workspace (the legacy midigenesis_mcp is unchanged).
add_executable(midigenesis_ws_mcp mcp_main.cpp)
target_link_libraries(midigenesis_ws_mcp PRIVATE mg_mcp mg_workspace_qt)
mg_apply_flags(midigenesis_ws_mcp)

foreach(_pair "mg_ws_cli:^(mg_core|mg_workspace_qt)$" "midigenesis_ws:^(mg_ws_cli)$" "midigenesis_ws_mcp:^(mg_mcp|mg_workspace_qt)$")
    string(REPLACE ":" ";" _parts "${_pair}")
    list(GET _parts 0 _tgt)
    list(GET _parts 1 _allowed)
    get_target_property(_links ${_tgt} LINK_LIBRARIES)
    foreach(_lib IN LISTS _links)
        if(NOT _lib MATCHES "${_allowed}")
            message(FATAL_ERROR "Architecture violation: ${_tgt} may not link ${_lib} (MG-332)")
        endif()
    endforeach()
endforeach()
