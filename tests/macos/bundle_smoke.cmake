# Chore C56: macOS bundle smoke check. Run on the installed tree or on the app inside the mounted .dmg:
#   cmake -DAPP=<prefix or mount>/MidiGenesis.app [-DEXPECT_VERSION=0.1.0] -P tests/macos/bundle_smoke.cmake
# It checks the bundle layout (notices and licence texts included) and Info.plist; that the command-line tools inside
# it start (--version) and that the studio opens its main window (--smoke-window, on the Cocoa platform plugin); the
# ad hoc signature (codesign --verify --deep --strict); and that no binary in the bundle still loads anything from the
# build machine (/opt/homebrew, /usr/local, /Users/, the Qt kit) or carries an absolute LC_RPATH. Every program runs in
# a clean environment (no Homebrew or Qt on PATH, QT_QPA_PLATFORM and QT_PLUGIN_PATH unset, a fresh HOME), so it is
# offline and finds Qt only inside the bundle. Not registered in ctest: macos-ci runs it on the mounted .dmg.
cmake_minimum_required(VERSION 3.21)
if(NOT APPLE)
    message(FATAL_ERROR "bundle_smoke: macOS only")
endif()
if(NOT DEFINED APP OR NOT IS_DIRECTORY "${APP}")
    message(FATAL_ERROR "bundle_smoke: pass -DAPP=<path to MidiGenesis.app> (got '${APP}')")
endif()
get_filename_component(APP "${APP}" ABSOLUTE)
set(_fail 0)
macro(_bad msg)
    message(SEND_ERROR "bundle_smoke: FAIL ${msg}")
    math(EXPR _fail "${_fail} + 1")
endmacro()

# 1. Layout.
foreach(_p Contents/Info.plist Contents/MacOS/midigenesis_studio Contents/Frameworks Contents/PlugIns/platforms
           Contents/Resources/LICENSE Contents/Resources/README.md Contents/Resources/THIRD_PARTY_NOTICES.md
           Contents/Resources/licenses/Qt-LICENSE-LGPL3.txt Contents/Resources/licenses/Qt-LICENSE-GPL3.txt
           Contents/Resources/licenses/GNU-FDL-1.3.txt Contents/Resources/licenses/FFmpeg-LGPL-2.1-or-later.txt)
    if(NOT EXISTS "${APP}/${_p}")
        _bad("missing ${_p}")
    endif()
endforeach()
file(GLOB _cocoa "${APP}/Contents/PlugIns/platforms/libqcocoa.dylib")
if(NOT _cocoa)
    _bad("no Cocoa platform plugin (PlugIns/platforms/libqcocoa.dylib)")
endif()
if(EXISTS "${APP}/Contents/Resources/THIRD_PARTY_NOTICES.md")
    file(READ "${APP}/Contents/Resources/THIRD_PARTY_NOTICES.md" _notices)
    string(TOLOWER "${_notices}" _notices)
    if(NOT _notices MATCHES "written offer")
        _bad("THIRD_PARTY_NOTICES.md has no LGPL written offer")
    endif()
endif()

# 2. Info.plist (plutil ships with macOS).
foreach(_kv "CFBundleExecutable=midigenesis_studio" "CFBundlePackageType=APPL" "CFBundleName=MidiGenesis")
    string(REPLACE "=" ";" _kv "${_kv}")
    list(GET _kv 0 _k)
    list(GET _kv 1 _want)
    execute_process(COMMAND plutil -extract ${_k} raw -o - "${APP}/Contents/Info.plist"
                    OUTPUT_VARIABLE _got OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE _rc)
    if(NOT _rc EQUAL 0 OR NOT _got STREQUAL _want)
        _bad("Info.plist ${_k} is '${_got}', want '${_want}'")
    endif()
endforeach()
if(DEFINED EXPECT_VERSION)
    execute_process(COMMAND plutil -extract CFBundleShortVersionString raw -o - "${APP}/Contents/Info.plist"
                    OUTPUT_VARIABLE _got OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT _got STREQUAL EXPECT_VERSION)
        _bad("Info.plist version is '${_got}', want '${EXPECT_VERSION}'")
    endif()
endif()

# 3. The programs start from inside the bundle, in a clean environment: env -i drops PATH additions, QT_QPA_PLATFORM,
#    QT_PLUGIN_PATH and any provider key; HOME is a fresh folder, so no saved settings or consent apply.
set(_home "${CMAKE_CURRENT_BINARY_DIR}/bundle_smoke_home")
file(REMOVE_RECURSE "${_home}")
file(MAKE_DIRECTORY "${_home}")
set(_clean env -i "PATH=/usr/bin:/bin" "HOME=${_home}" "TMPDIR=${_home}")
# 3a. The studio opens its main window (owner 2026-12-08: every package must). --smoke-window is the non-interactive
#     --smoke-test start (no start screen, no LM Studio detection, no prompt, no connection); it prints one line and
#     exits 0 only if the window is visible. TIMEOUT stops only the process started here.
set(_studio "${APP}/Contents/MacOS/midigenesis_studio")
if(EXISTS "${_studio}")
    execute_process(COMMAND ${_clean} "${_studio}" --smoke-window --profile "${_home}/profile"
                    RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err TIMEOUT 120)
    string(STRIP "${_out}" _out)
    if(NOT _rc EQUAL 0 OR NOT _out MATCHES "main window shown: yes" OR NOT _out MATCHES "qpa=cocoa")
        _bad("midigenesis_studio --smoke-window: exit ${_rc}, stdout '${_out}', stderr '${_err}' (want 'main window shown: yes ... qpa=cocoa')")
    else()
        message(STATUS "bundle_smoke: ${_out}")
    endif()
endif()
# 3b. The command-line tools: --version prints build provenance and exits.
foreach(_t midigenesis midigenesis_mcp midigenesis_ws midigenesis_ws_mcp)
    set(_exe "${APP}/Contents/MacOS/${_t}")
    if(NOT EXISTS "${_exe}")
        _bad("missing Contents/MacOS/${_t}")
        continue()
    endif()
    execute_process(COMMAND ${_clean} "${_exe}" --version
                    RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err TIMEOUT 60)
    if(NOT _rc EQUAL 0)
        _bad("${_t} --version exited ${_rc}: ${_err}")
    else()
        message(STATUS "bundle_smoke: ${_t} --version ok")
    endif()
endforeach()

# 4. Ad hoc signature, valid for the whole bundle.
execute_process(COMMAND codesign --verify --deep --strict "${APP}" RESULT_VARIABLE _rc ERROR_VARIABLE _err)
if(NOT _rc EQUAL 0)
    _bad("codesign --verify --deep --strict: ${_err}")
endif()
execute_process(COMMAND codesign -dv "${APP}" RESULT_VARIABLE _rc ERROR_VARIABLE _sig)
if(NOT _sig MATCHES "Signature=adhoc")
    _bad("bundle is not signed ad hoc (expected Signature=adhoc, no Developer ID)")
endif()

# 5. No binary loads from the build machine or has an absolute rpath. Mach-O files are found by their magic bytes
#    (feedfacf = 64-bit, cafebabe = universal), so plugins and frameworks are covered without guessing names.
file(GLOB_RECURSE _files LIST_DIRECTORIES false "${APP}/Contents/*")
set(_checked 0)
foreach(_f IN LISTS _files)
    if(IS_SYMLINK "${_f}")
        continue()
    endif()
    file(READ "${_f}" _magic LIMIT 4 HEX)
    if(NOT _magic MATCHES "^(cffaedfe|cafebabe)$")
        continue()
    endif()
    math(EXPR _checked "${_checked} + 1")
    file(RELATIVE_PATH _rel "${APP}" "${_f}")
    execute_process(COMMAND otool -L "${_f}" OUTPUT_VARIABLE _libs)
    execute_process(COMMAND otool -l "${_f}" OUTPUT_VARIABLE _loads)
    execute_process(COMMAND otool -D "${_f}" OUTPUT_VARIABLE _id OUTPUT_STRIP_TRAILING_WHITESPACE)
    string(REGEX REPLACE "^[^\n]*\n?" "" _id "${_id}")
    if(_id AND NOT _id MATCHES "^@")
        _bad("${_rel} has the install id ${_id} (a build-machine path)")
    endif()
    string(REGEX MATCHALL "\n[\t ]+(/[^ \n]+)" _deps "${_libs}")
    foreach(_d IN LISTS _deps)
        string(STRIP "${_d}" _d)
        if(_d STREQUAL _id)
            continue()
        endif()
        if(NOT _d MATCHES "^(/System/Library/|/usr/lib/)")
            _bad("${_rel} loads ${_d} (only @rpath/@executable_path/@loader_path, /System and /usr/lib are allowed)")
        endif()
    endforeach()
    string(REGEX MATCHALL "cmd LC_RPATH\n[^\n]*\n[\t ]+path [^ \n]+" _rpaths "${_loads}")
    foreach(_r IN LISTS _rpaths)
        string(REGEX REPLACE ".*path " "" _r "${_r}")
        if(NOT _r MATCHES "^@")
            _bad("${_rel} has absolute LC_RPATH ${_r}")
        endif()
    endforeach()
endforeach()
if(_checked EQUAL 0)
    _bad("no Mach-O files found under ${APP}/Contents")
endif()

if(_fail GREATER 0)
    message(FATAL_ERROR "bundle_smoke: ${_fail} check(s) failed")
endif()
message(STATUS "bundle_smoke: PASS (${_checked} Mach-O files scanned)")
