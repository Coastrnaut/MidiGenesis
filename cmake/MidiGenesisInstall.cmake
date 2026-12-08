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
    # Windows takes the texts from the Qt installation; Linux and macOS from MIDIGENESIS_LICENSE_TEXTS_DIR (chores C55/C56).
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
        # Chores C55/C56 (Linux x64 and macOS arm64 packages): the aqt / install-qt-action and Homebrew Qt layouts have
        # no Licenses folder, and the repository keeps no copies of the FSF texts (the forbidden-term scan covers the
        # whole tree). The texts are taken from a directory on the build machine instead (no download):
        # MIDIGENESIS_LICENSE_TEXTS_DIR, on Linux by default the system's common-licenses folder (base-files). macOS has
        # no such folder: its default stays empty and the macOS package build sets the variable (chore C56). Qt's
        # combined LGPL3/GPL3 file of the Windows package ships as its two texts. A missing file is a warning, as on
        # Windows; the package smoke checks that all four are in the package.
        if(APPLE)
            set(_mg_lic_default "")
        else()
            set(_mg_lic_default "/usr/share/common-licenses")
        endif()
        set(MIDIGENESIS_LICENSE_TEXTS_DIR "${_mg_lic_default}" CACHE PATH
            "Directory with the LGPL-3, GPL-3, GFDL-1.3 and LGPL-2.1 texts for the package (Linux: /usr/share/common-licenses)")
        set(_mg_lic_dest ${CMAKE_INSTALL_DATADIR}/midigenesis/licenses)
        foreach(_pair "LGPL-3|Qt-LICENSE-LGPL3.txt" "GPL-3|Qt-LICENSE-GPL3.txt" "GFDL-1.3|GNU-FDL-1.3.txt"
                      "LGPL-2.1|FFmpeg-LGPL-2.1-or-later.txt")
            string(REPLACE "|" ";" _p "${_pair}")
            list(GET _p 0 _src)
            list(GET _p 1 _dst)
            if(NOT MIDIGENESIS_LICENSE_TEXTS_DIR STREQUAL "" AND EXISTS "${MIDIGENESIS_LICENSE_TEXTS_DIR}/${_src}")
                install(FILES "${MIDIGENESIS_LICENSE_TEXTS_DIR}/${_src}" DESTINATION ${_mg_lic_dest} RENAME ${_dst})
            else()
                message(WARNING "License text not found: ${MIDIGENESIS_LICENSE_TEXTS_DIR}/${_src}")
            endif()
        endforeach()
    endif()
endif()

# Chore C55: the Linux package finds its deployed Qt libraries in lib/ next to bin/ (qt_generate_deploy_app_script
# copies them there), so every installed program gets that RPATH. Windows and macOS are unchanged.
if(UNIX AND NOT APPLE)
    foreach(_mg_t midigenesis midigenesis_mcp midigenesis_studio midigenesis_ws midigenesis_ws_mcp midigenesis_visualhost)
        if(TARGET ${_mg_t})
            set_target_properties(${_mg_t} PROPERTIES INSTALL_RPATH "$ORIGIN/../${CMAKE_INSTALL_LIBDIR}")
        endif()
    endforeach()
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

# Packages (no installer framework; publication is an owner action). Windows: ZIP (no signing). Linux: TGZ (chore C55).
# macOS: chore C56 sets its generator and name in the APPLE branch.
set(CPACK_PACKAGE_NAME "MidiGenesis")
set(CPACK_PACKAGE_VENDOR "MidiGenesis contributors")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
if(WIN32)
    set(CPACK_GENERATOR "ZIP")
    set(CPACK_PACKAGE_FILE_NAME "MidiGenesis-${PROJECT_VERSION}-win64")
elseif(APPLE)
    # ---- chore C56 (macOS arm64 package): generator and file name go here ----
    set(CPACK_GENERATOR "TGZ")
    set(CPACK_PACKAGE_FILE_NAME "MidiGenesis-${PROJECT_VERSION}-macos-arm64")
else()
    set(CPACK_GENERATOR "TGZ")
    set(CPACK_PACKAGE_FILE_NAME "MidiGenesis-${PROJECT_VERSION}-linux-x64")
endif()
set(CPACK_RESOURCE_FILE_LICENSE "${PROJECT_SOURCE_DIR}/LICENSE")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
set(CPACK_PACKAGE_DIRECTORY "${CMAKE_BINARY_DIR}/package")
include(CPack)
