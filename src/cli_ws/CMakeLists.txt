# MG-332: workspace-enabled command line (ADR R3-0001: workspace access from the command line and MCP is a separate
# target because the storage adapter needs Qt Core + Qt Sql). The legacy Qt-free `midigenesis` and `midigenesis_mcp`
# targets are not changed. No Widgets.
# MG-1196 T011 (owner decision, option A, "Link studio to network"): mg_ws_cli links the Qt support library
# (mg_qtsupport) for one provider call only: `studio critique s5a` reaches local:qwen through the guarded
# OpenAI-compatible client in local-only network mode (studio_host.cpp callLocalModel). Zero outbound connections until
# the recorded consent is found, loopback hosts only, no silent fallback. mg_core stays Qt-free and network-free.
# MG-662: studio_host.cpp injects the SQLite store into the Qt-free studio command family (mg_studio_cli).
# MG-3656: `factory` (the shared command code of src/cli plus the Claude Code CLI route over the MG-1208 provider).
add_library(mg_ws_cli STATIC ws_cli.cpp ws_cli.h studio_host.cpp studio_host.h write_guard.h factory_host.cpp factory_host.h factory_detach.cpp factory_detach.h
            ../cli/factory_batch_cli.cpp ../cli/factory_batch_cli.h)
target_include_directories(mg_ws_cli PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(mg_ws_cli PUBLIC mg_core mg_workspace_qt mg_studio_cli mg_qtsupport)
# docs/lab/macos.md MAC-SEC-001: on macOS the key ring talks to the Keychain (Security.framework), as the Windows key ring
# talks to the Credential Manager (Advapi32, a default MSVC library). The two system frameworks are the only additions
# to the MG-332 allow-list below, and only on macOS.
set(_mg_ws_cli_allowed "^(mg_core|mg_workspace_qt|mg_studio_cli|mg_qtsupport)$")
if(APPLE)
    target_link_libraries(mg_ws_cli PRIVATE "-framework Security" "-framework CoreFoundation")
    set(_mg_ws_cli_allowed "^(mg_core|mg_workspace_qt|mg_studio_cli|mg_qtsupport|-framework Security|-framework CoreFoundation)$")
endif()
mg_apply_flags(mg_ws_cli)

add_executable(midigenesis_ws main.cpp)
target_link_libraries(midigenesis_ws PRIVATE mg_ws_cli)
mg_apply_flags(midigenesis_ws)

# Workspace-enabled MCP host: the MG-331 song tools bound to one workspace (the legacy midigenesis_mcp is unchanged).
add_executable(midigenesis_ws_mcp mcp_main.cpp)
target_link_libraries(midigenesis_ws_mcp PRIVATE mg_mcp mg_workspace_qt)
mg_apply_flags(midigenesis_ws_mcp)

foreach(_pair "mg_ws_cli:${_mg_ws_cli_allowed}" "midigenesis_ws:^(mg_ws_cli)$" "midigenesis_ws_mcp:^(mg_mcp|mg_workspace_qt)$")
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

# MG-662 (R6-061): deploy the Qt runtime (DLLs and the SQL driver plugin) next to midigenesis_ws and midigenesis_ws_mcp
# so both start without the Qt bin folder on PATH. One windeployqt run per configuration for both programs (they share
# the output folder), recorded by a stamp file. Without windeployqt the build says which folder must be on PATH, and
# the test cli.r6_ws_starts_without_qt_path fails with the same message.
# Chore C45 (Round 7 L5a): windeployqt exists on Windows only. Off Windows the build-tree RPATH that Qt's CMake config
# sets finds the Qt runtime, so there is no deployment step and no warning.
if(NOT WIN32)
    set(MG_WS_QT_DEPLOY ON CACHE INTERNAL
        "build-tree RPATH from Qt's CMake config finds the Qt runtime (no deployment step off Windows)")
    return()
endif()
set(MG_WS_QT_DEPLOY OFF CACHE INTERNAL "MG-662: Qt runtime deployed next to the workspace tools")
set(_mg_windeployqt "")
if(TARGET Qt6::windeployqt)
    set(_mg_windeployqt "$<TARGET_FILE:Qt6::windeployqt>")
else()
    get_target_property(_mg_qmake Qt6::qmake IMPORTED_LOCATION)
    if(_mg_qmake)
        get_filename_component(_mg_qt_bin_guess "${_mg_qmake}" DIRECTORY)
        find_program(MG_WINDEPLOYQT_EXE windeployqt HINTS "${_mg_qt_bin_guess}" NO_DEFAULT_PATH)
        if(MG_WINDEPLOYQT_EXE)
            set(_mg_windeployqt "${MG_WINDEPLOYQT_EXE}")
        endif()
    endif()
endif()
if(_mg_windeployqt)
    set(MG_WS_QT_DEPLOY ON CACHE INTERNAL "MG-662: Qt runtime deployed next to the workspace tools")
    set(_mg_deploy_stamp "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/mg-qt-deployed.stamp")
    add_custom_command(OUTPUT "${_mg_deploy_stamp}"
        COMMAND "${_mg_windeployqt}" $<IF:$<CONFIG:Debug>,--debug,--release> --no-translations --no-compiler-runtime
                --verbose 0 "$<TARGET_FILE:midigenesis_ws>" "$<TARGET_FILE:midigenesis_ws_mcp>"
        COMMAND ${CMAKE_COMMAND} -E touch "${_mg_deploy_stamp}"
        DEPENDS midigenesis_ws midigenesis_ws_mcp "$<TARGET_FILE:midigenesis_ws>" "$<TARGET_FILE:midigenesis_ws_mcp>"
        COMMENT "Deploying the Qt runtime next to midigenesis_ws and midigenesis_ws_mcp (MG-662)"
        VERBATIM)
    add_custom_target(mg_ws_qt_deploy ALL DEPENDS "${_mg_deploy_stamp}")
elseif(APPLE)
    # docs/lab/macos.md MAC-CFG-003: on macOS the dynamic loader finds the Qt frameworks from the load commands of the
    # build tree's binaries (absolute install names with Homebrew Qt, LC_RPATH with an @rpath Qt), never from PATH, so
    # they start without any PATH setting and nothing is copied. A relocatable package would use macdeployqt on an
    # app bundle; that is packaging work, not done here.
    set(MG_WS_QT_DEPLOY ON CACHE INTERNAL "MG-662: Qt runtime deployed next to the workspace tools")
    message(STATUS "MG-662 (macOS): midigenesis_ws and midigenesis_ws_mcp find Qt through their load commands; no deployment step")
else()
    message(WARNING "MG-662: windeployqt was not found, so the Qt runtime is not deployed next to midigenesis_ws and "
                    "midigenesis_ws_mcp; put the Qt bin folder (${Qt6_DIR}/../../../bin) on PATH to run them")
endif()
