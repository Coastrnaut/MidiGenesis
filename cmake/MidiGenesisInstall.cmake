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
        # Fallback (lead decision 2026-12-08, chore C56): when that directory has no LGPL-3 or GFDL-1.3 text (the macOS
        # runner image and Qt kit), the unmodified upstream copies in docs/licenses/texts are used. GPL-3 and LGPL-2.1
        # always come from the build machine and are never committed.
        foreach(_pair "LGPL-3|Qt-LICENSE-LGPL3.txt|LGPL-3.0.txt" "GPL-3|Qt-LICENSE-GPL3.txt|" "GFDL-1.3|GNU-FDL-1.3.txt|GFDL-1.3.txt"
                      "LGPL-2.1|FFmpeg-LGPL-2.1-or-later.txt|")
            string(REPLACE "|" ";" _p "${_pair}")
            list(GET _p 0 _src)
            list(GET _p 1 _dst)
            list(GET _p 2 _repo)
            if(NOT MIDIGENESIS_LICENSE_TEXTS_DIR STREQUAL "" AND EXISTS "${MIDIGENESIS_LICENSE_TEXTS_DIR}/${_src}")
                install(FILES "${MIDIGENESIS_LICENSE_TEXTS_DIR}/${_src}" DESTINATION ${_mg_lic_dest} RENAME ${_dst})
            elseif(_repo AND EXISTS "${PROJECT_SOURCE_DIR}/docs/licenses/texts/${_repo}")
                install(FILES "${PROJECT_SOURCE_DIR}/docs/licenses/texts/${_repo}" DESTINATION ${_mg_lic_dest} RENAME ${_dst})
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
    # Off Windows the deploy scripts above are no-ops for these programs: Qt deploys a macOS program only from an app
    # bundle (they use NO_UNSUPPORTED_PLATFORM_ERROR). So after every install step above, this block moves the installed
    # programs into MidiGenesis.app/Contents/MacOS, copies share/midigenesis (notices, licence texts) into
    # Contents/Resources, writes Info.plist, runs macdeployqt once for all of them (shared Contents/Frameworks and
    # PlugIns), signs the bundle ad hoc (no Developer ID, no notarization) and verifies the signature.
    if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_studio)
        find_program(MG_MACDEPLOYQT macdeployqt HINTS "${QT6_INSTALL_PREFIX}/bin" NO_DEFAULT_PATH)
        find_program(MG_CODESIGN codesign)
        if(NOT MG_MACDEPLOYQT OR NOT MG_CODESIGN)
            message(WARNING "macOS package: macdeployqt (${QT6_INSTALL_PREFIX}/bin) or codesign not found; the bundle step is skipped")
        else()
            set(_mg_osx_min "${CMAKE_OSX_DEPLOYMENT_TARGET}")
            if(NOT _mg_osx_min)
                set(_mg_osx_min "26.0")
            endif()
            install(CODE "
                set(MG_MACDEPLOYQT \"${MG_MACDEPLOYQT}\")
                set(MG_CODESIGN \"${MG_CODESIGN}\")
                set(MG_VERSION \"${PROJECT_VERSION}\")
                set(MG_OSX_MIN \"${_mg_osx_min}\")
                set(MG_BINDIR \"${CMAKE_INSTALL_BINDIR}\")
            ")
            install(CODE [==[
                set(_root "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}")
                set(_app "${_root}/MidiGenesis.app")
                file(REMOVE_RECURSE "${_app}")
                file(MAKE_DIRECTORY "${_app}/Contents/MacOS" "${_app}/Contents/Resources")
                # The studio is the bundle executable; the command-line tools sit beside it and share its frameworks.
                set(_tools midigenesis_studio midigenesis midigenesis_mcp midigenesis_ws midigenesis_ws_mcp midigenesis_visualhost)
                set(_extra "")
                foreach(_t IN LISTS _tools)
                    if(EXISTS "${_root}/${MG_BINDIR}/${_t}")
                        file(RENAME "${_root}/${MG_BINDIR}/${_t}" "${_app}/Contents/MacOS/${_t}")
                        if(NOT _t STREQUAL "midigenesis_studio")
                            list(APPEND _extra "-executable=${_app}/Contents/MacOS/${_t}")
                        endif()
                    endif()
                endforeach()
                if(NOT EXISTS "${_app}/Contents/MacOS/midigenesis_studio")
                    message(FATAL_ERROR "macOS package: midigenesis_studio was not installed")
                endif()
                if(IS_DIRECTORY "${_root}/${MG_BINDIR}/extensions")
                    file(RENAME "${_root}/${MG_BINDIR}/extensions" "${_app}/Contents/MacOS/extensions")
                endif()
                # LICENSE, README and THIRD_PARTY_NOTICES (with the LGPL written offer) travel inside the bundle as well, so
                # a copied MidiGenesis.app keeps them; share/midigenesis stays beside it in the archive.
                if(IS_DIRECTORY "${_root}/share/midigenesis")
                    file(COPY "${_root}/share/midigenesis/" DESTINATION "${_app}/Contents/Resources")
                endif()
                file(GLOB _left "${_root}/${MG_BINDIR}/*")
                if(NOT _left)
                    file(REMOVE_RECURSE "${_root}/${MG_BINDIR}")
                endif()
                file(WRITE "${_app}/Contents/Info.plist" "<?xml version=\"1.0\" encoding=\"UTF-8\"?>
<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">
<plist version=\"1.0\">
<dict>
  <key>CFBundleDevelopmentRegion</key><string>en</string>
  <key>CFBundleExecutable</key><string>midigenesis_studio</string>
  <key>CFBundleIdentifier</key><string>local.midigenesis.studio</string>
  <key>CFBundleInfoDictionaryVersion</key><string>6.0</string>
  <key>CFBundleName</key><string>MidiGenesis</string>
  <key>CFBundleDisplayName</key><string>MidiGenesis</string>
  <key>CFBundlePackageType</key><string>APPL</string>
  <key>CFBundleShortVersionString</key><string>${MG_VERSION}</string>
  <key>CFBundleVersion</key><string>${MG_VERSION}</string>
  <key>LSMinimumSystemVersion</key><string>${MG_OSX_MIN}</string>
  <key>NSHighResolutionCapable</key><true/>
  <key>NSPrincipalClass</key><string>NSApplication</string>
</dict>
</plist>
    ")
                execute_process(COMMAND "${MG_MACDEPLOYQT}" "${_app}" ${_extra} -always-overwrite
                                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
                if(NOT _rc EQUAL 0)
                    message(FATAL_ERROR "macOS package: macdeployqt failed (${_rc}): ${_out}${_err}")
                endif()
                # MAC-CI-007: macdeployqt copies every Qt Sql driver in the kit; the workspace store uses only QSQLITE. The
                # aqt kit's mimer, odbc and psql drivers load client libraries from outside the bundle (/usr/local,
                # /Applications/Postgres.app), so keep only libqsqlite.
                file(GLOB _sqldrivers "${_app}/Contents/PlugIns/sqldrivers/*.dylib")
                foreach(_drv IN LISTS _sqldrivers)
                    get_filename_component(_drv_name "${_drv}" NAME)
                    if(NOT _drv_name STREQUAL "libqsqlite.dylib")
                        file(REMOVE "${_drv}")
                        message(STATUS "macOS package: removed unused Qt Sql driver ${_drv_name}")
                    endif()
                endforeach()
                # macdeployqt leaves the build machine's path as the install id (LC_ID_DYLIB) of frameworks that are only
                # pulled in indirectly (seen with Homebrew's split Qt kegs: QtDBus, QtSql, QtMultimedia, QtQml*). dyld does
                # not load by that id, but it leaks a local path, so give each the id macdeployqt gives the others.
                file(GLOB _fws "${_app}/Contents/Frameworks/*.framework" "${_app}/Contents/Frameworks/*.dylib")
                foreach(_fw IN LISTS _fws)
                    if(_fw MATCHES "\\.framework$")
                        get_filename_component(_name "${_fw}" NAME_WE)
                        set(_bin "${_fw}/Versions/A/${_name}")
                        set(_rel "${_name}.framework/Versions/A/${_name}")
                    else()
                        set(_bin "${_fw}")
                        get_filename_component(_rel "${_fw}" NAME)
                    endif()
                    if(NOT EXISTS "${_bin}")
                        continue()
                    endif()
                    execute_process(COMMAND otool -D "${_bin}" OUTPUT_VARIABLE _id OUTPUT_STRIP_TRAILING_WHITESPACE)
                    string(REGEX REPLACE "^[^\n]*\n" "" _id "${_id}")
                    if(_id AND NOT _id MATCHES "^@")
                        execute_process(COMMAND install_name_tool -id "@executable_path/../Frameworks/${_rel}" "${_bin}"
                                        RESULT_VARIABLE _rc ERROR_VARIABLE _err)
                        if(NOT _rc EQUAL 0)
                            message(FATAL_ERROR "macOS package: install_name_tool -id ${_rel} failed (${_rc}): ${_err}")
                        endif()
                    endif()
                    # Some bundled dylibs (Homebrew dbus, jpeg-turbo) keep an absolute LC_RPATH to their build cellar. On a
                    # machine that has that folder, their @rpath loads could resolve outside the bundle, so remove them.
                    execute_process(COMMAND otool -l "${_bin}" OUTPUT_VARIABLE _loads)
                    string(REGEX MATCHALL "cmd LC_RPATH\n[^\n]*\n[\t ]+path [^ \n]+" _rpaths "${_loads}")
                    foreach(_r IN LISTS _rpaths)
                        string(REGEX REPLACE ".*path " "" _r "${_r}")
                        if(NOT _r MATCHES "^@")
                            execute_process(COMMAND install_name_tool -delete_rpath "${_r}" "${_bin}"
                                            RESULT_VARIABLE _rc ERROR_VARIABLE _err)
                            if(NOT _rc EQUAL 0)
                                message(FATAL_ERROR "macOS package: install_name_tool -delete_rpath on ${_rel} failed (${_rc}): ${_err}")
                            endif()
                        endif()
                    endforeach()
                endforeach()
                # macdeployqt rewrites install names, which breaks the linker's ad hoc signatures, and arm64 macOS refuses
                # to start a binary with an invalid one: sign the whole bundle again (ad hoc), then verify it.
                execute_process(COMMAND "${MG_CODESIGN}" --force --deep --sign - "${_app}" RESULT_VARIABLE _rc ERROR_VARIABLE _err)
                if(NOT _rc EQUAL 0)
                    message(FATAL_ERROR "macOS package: ad hoc codesign failed (${_rc}): ${_err}")
                endif()
                execute_process(COMMAND "${MG_CODESIGN}" --verify --deep --strict "${_app}" RESULT_VARIABLE _rc ERROR_VARIABLE _err)
                if(NOT _rc EQUAL 0)
                    message(FATAL_ERROR "macOS package: codesign --verify failed (${_rc}): ${_err}")
                endif()
                message(STATUS "macOS package: ${_app} deployed and signed ad hoc")
            ]==])
        endif()
    endif()
    # A drag-and-drop disk image: MidiGenesis.app at the image root beside the Applications link that CPack adds, and
    # share/ (notices and licence texts). The shared CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON below would put both in a
    # folder inside the image, so a CPack project config file, read when cpack runs, turns it off for DragNDrop only.
    set(CPACK_GENERATOR "DragNDrop")
    set(CPACK_DMG_VOLUME_NAME "MidiGenesis ${PROJECT_VERSION}")
    set(CPACK_DMG_FORMAT "UDZO")
    set(CPACK_PACKAGE_FILE_NAME "MidiGenesis-${PROJECT_VERSION}-macos-arm64")
    file(WRITE "${CMAKE_BINARY_DIR}/MidiGenesisCPackMacOS.cmake"
         "if(CPACK_GENERATOR STREQUAL \"DragNDrop\")\n  set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY OFF)\nendif()\n")
    set(CPACK_PROJECT_CONFIG_FILE "${CMAKE_BINARY_DIR}/MidiGenesisCPackMacOS.cmake")
else()
    set(CPACK_GENERATOR "TGZ")
    set(CPACK_PACKAGE_FILE_NAME "MidiGenesis-${PROJECT_VERSION}-linux-x64")
endif()
set(CPACK_RESOURCE_FILE_LICENSE "${PROJECT_SOURCE_DIR}/LICENSE")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
set(CPACK_PACKAGE_DIRECTORY "${CMAKE_BINARY_DIR}/package")
include(CPack)
