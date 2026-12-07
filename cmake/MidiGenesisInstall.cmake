# Install/package rules (MG-004, MG-123).
# Layout (relative to the install prefix):
#   bin/                       midigenesis.exe, midigenesis_studio.exe, midigenesis_ws.exe (workspace CLI),
#                              midigenesis_mcp.exe (MCP stdio server), midigenesis_ws_mcp.exe (workspace MCP server),
#                              midigenesis_visualhost.exe (optional projectM visualiser host), Qt + VC++ runtime DLLs,
#                              qt.conf
#   bin/extensions/<id>/       out-of-process extensions (sample extension only)
#   plugins/                   Qt plugins deployed by qt_generate_deploy_app_script (windeployqt)
#   share/midigenesis/         LICENSE, README, THIRD_PARTY_NOTICES, licenses/ (incl. the generated
#                              Qt-third-party-attributions.html, owner decision OD-3)
include(GNUInstallDirs)
install(TARGETS midigenesis RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
# Owner decision 2026-12-01 ("Add both tools, keep DLLs"): the Qt-free MCP stdio server ships next to the CLI.
install(TARGETS midigenesis_mcp RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES "${PROJECT_SOURCE_DIR}/LICENSE" "${PROJECT_SOURCE_DIR}/README.md" DESTINATION ${CMAKE_INSTALL_DATADIR}/midigenesis)
if(EXISTS "${PROJECT_SOURCE_DIR}/docs/licenses/THIRD_PARTY_NOTICES.md")
    install(FILES "${PROJECT_SOURCE_DIR}/docs/licenses/THIRD_PARTY_NOTICES.md" DESTINATION ${CMAKE_INSTALL_DATADIR}/midigenesis)
endif()
if(TARGET sample_extension)
    install(TARGETS sample_extension RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}/extensions/sample_extension)
    install(FILES "${PROJECT_SOURCE_DIR}/plugins/sample_extension/extension.json"
            DESTINATION ${CMAKE_INSTALL_BINDIR}/extensions/sample_extension)
endif()

# License texts required by the LGPL components (MG-133), copied from the developer's own Qt
# installation (no download). Missing files fail the package check.
if(MIDIGENESIS_BUILD_QT AND DEFINED QT6_INSTALL_PREFIX)
    get_filename_component(_mg_qt_root "${QT6_INSTALL_PREFIX}/../.." ABSOLUTE)
    # Chore C45 (Round 7 L5a): the ZIP package is Windows-only (win64 name, VC++ runtime) and the aqt / install-qt-action
    # layout used off Windows has no Licenses folder, so the packaged licence texts are collected on Windows only.
    if(WIN32)
        set(_mg_lic_dest ${CMAKE_INSTALL_DATADIR}/midigenesis/licenses)
        # Qt-third-party-attributions.html is generated from the deployed tree at the end of this file (OD-3).
        foreach(_pair "Licenses/LICENSE|Qt-LICENSE-LGPL3-GPL3.txt" "Licenses/LICENSE.FDL|GNU-FDL-1.3.txt")
            string(REPLACE "|" ";" _p "${_pair}")
            list(GET _p 0 _src)
            list(GET _p 1 _dst)
            if(EXISTS "${_mg_qt_root}/${_src}")
                install(FILES "${_mg_qt_root}/${_src}" DESTINATION ${_mg_lic_dest} RENAME ${_dst})
            else()
                message(WARNING "License file not found in the Qt installation: ${_mg_qt_root}/${_src}")
            endif()
        endforeach()
        set(_mg_lgpl21 "${QT6_INSTALL_PREFIX}/share/qt6/wayland/protocols/appmenu/LGPL-2.1-or-later.txt")
        if(EXISTS "${_mg_lgpl21}")
            install(FILES "${_mg_lgpl21}" DESTINATION ${_mg_lic_dest} RENAME FFmpeg-LGPL-2.1-or-later.txt)
        else()
            message(WARNING "LGPL-2.1 text not found at ${_mg_lgpl21}")
        endif()
    else()
        message(STATUS "Qt licence texts for the package are collected only for the Windows package (chore C45)")
    endif()
endif()

# Microsoft VC++ runtime (redistributable under Microsoft's terms) so a clean Windows machine can run it.
set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION ${CMAKE_INSTALL_BINDIR})
set(CMAKE_INSTALL_UCRT_LIBRARIES OFF)  # UCRT is part of Windows 10/11
include(InstallRequiredSystemLibraries)

# The deployment tool options below are windeployqt options (chore C45): off Windows qt_generate_deploy_app_script runs
# without them.
set(_mg_deploy_tool_options "")
if(WIN32)
    set(_mg_deploy_tool_options DEPLOY_TOOL_OPTIONS --no-opengl-sw --no-system-d3d-compiler
        --exclude-plugins qsqlibase,qsqlmimer,qsqloci,qsqlodbc,qsqlpsql)
elseif(MIDIGENESIS_BUILD_QT)
    # Off Windows the deploy script walks midigenesis_studio's link libraries from this (top-level) scope, where the
    # optional Qt6::OpenGL/OpenGLWidgets targets that src/gui found are not visible (Qt warned "non-existent target");
    # finding them here as well makes them visible. Windows deploys with windeployqt, which does not walk them.
    find_package(Qt6 QUIET COMPONENTS OpenGL OpenGLWidgets)
endif()
if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_studio)
    install(TARGETS midigenesis_studio RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    # Ship only what the studio uses (MG-133 review): no software OpenGL (Mesa), no system D3D compiler,
    # and only the SQLite SQL driver.
    qt_generate_deploy_app_script(TARGET midigenesis_studio OUTPUT_SCRIPT _mg_deploy_script NO_UNSUPPORTED_PLATFORM_ERROR
        ${_mg_deploy_tool_options})
    install(SCRIPT ${_mg_deploy_script})
endif()

# Owner decision 2026-12-01 ("Add both tools, keep DLLs"): the workspace CLI (Qt Core + Qt Sql + the SQLite driver)
# ships with its own Qt deployment step and the same exclusions; the app-local VC++ runtime above stays (OD-2).
if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws)
    install(TARGETS midigenesis_ws RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    qt_generate_deploy_app_script(TARGET midigenesis_ws OUTPUT_SCRIPT _mg_ws_deploy_script NO_UNSUPPORTED_PLATFORM_ERROR
        ${_mg_deploy_tool_options})
    install(SCRIPT ${_mg_ws_deploy_script})
endif()

# RP-178 F8-04: every program a user guide tells the user to run is installed. The workspace MCP server
# (docs/cli/README.md and docs/mcp/README.md "Workspace server"; full originals docs/lab/reference/guides/workspace-cli.md
# "Assistant access" and docs/lab/reference/guides/song-and-album.md "Claude Code over MCP"; Qt Core + Qt Sql) and the
# optional visualiser host (docs/lab/reference/guides/visual-bridge.md; Qt Gui, loads a user-installed libprojectM at runtime, which is never shipped)
# ship next to the other tools, each with its own Qt deployment step and the same exclusions as midigenesis_ws.
if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws_mcp)
    install(TARGETS midigenesis_ws_mcp RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    qt_generate_deploy_app_script(TARGET midigenesis_ws_mcp OUTPUT_SCRIPT _mg_ws_mcp_deploy_script NO_UNSUPPORTED_PLATFORM_ERROR
        ${_mg_deploy_tool_options})
    install(SCRIPT ${_mg_ws_mcp_deploy_script})
endif()
if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_visualhost)
    install(TARGETS midigenesis_visualhost RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    qt_generate_deploy_app_script(TARGET midigenesis_visualhost OUTPUT_SCRIPT _mg_visualhost_deploy_script NO_UNSUPPORTED_PLATFORM_ERROR
        ${_mg_deploy_tool_options})
    install(SCRIPT ${_mg_visualhost_deploy_script})
endif()

# Owner decision OD-3 (2026-12-01, "Generate full page"): after every deployment step, generate the complete Qt
# third-party attribution page from the deployed tree and the Qt documentation installed with Qt (no download).
# An unmapped Qt DLL or plugin stops the install so that a new module always gets a license review. MG-856 (R6-281):
# the page is written by `mg_repo_check qt-attribution generate` through cmake/qt_attribution.cmake, so installing and
# packaging need CMake and the C++ tools only.
if(MIDIGENESIS_BUILD_QT AND DEFINED QT6_INSTALL_PREFIX)
    set(_mg_qt_docs "${_mg_qt_root}/Docs/Qt-${Qt6_VERSION}")
    if(TARGET mg_repo_check AND EXISTS "${_mg_qt_docs}")
        install(CODE "
            set(MG_QT_ATTRIBUTION_TOOL \"$<TARGET_FILE:mg_repo_check>\")
            set(MG_QT_DOCS \"${_mg_qt_docs}\")
            set(MG_QT_PACKAGE \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}\")
            set(MG_QT_ROOT \"${PROJECT_SOURCE_DIR}\")
            include(\"${PROJECT_SOURCE_DIR}/cmake/qt_attribution.cmake\")")
    else()
        message(WARNING "Qt third-party attributions not generated: mg_repo_check (MIDIGENESIS_BUILD_TESTS) or ${_mg_qt_docs} missing; the package check will fail")
    endif()
endif()

# ZIP package (no installer framework, no signing; publication is an owner action).
set(CPACK_GENERATOR "ZIP")
set(CPACK_PACKAGE_NAME "MidiGenesis")
set(CPACK_PACKAGE_VENDOR "MidiGenesis contributors")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_FILE_NAME "MidiGenesis-${PROJECT_VERSION}-win64")
set(CPACK_RESOURCE_FILE_LICENSE "${PROJECT_SOURCE_DIR}/LICENSE")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
set(CPACK_PACKAGE_DIRECTORY "${CMAKE_BINARY_DIR}/package")
include(CPack)
