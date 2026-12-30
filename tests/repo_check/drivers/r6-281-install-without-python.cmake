# CTest governance.r6_install_without_python (MG-856, R6-281): the install-time Qt attribution step, the package check
# and the SBOM run with Python removed from PATH (PATH = the CMake folder and the system folder) and write byte for byte what the former Python tools wrote for the
# same synthetic tree (golden files in tests/repo_check/r6-281/golden/, made by those tools before their deletion).
# Also covers the ZIP path (one top-level folder, unsafe member refused) and the clean-PATH launch path with a stand-in
# program (no real Qt program starts), and that the SBOM command refuses what nobody has reviewed (MG-133). Offline; everything is written under MG_WORK.
#
#   cmake -DMG_ROOT=<repo> -DMG_TOOL=<mg_repo_check> -DMG_STANDIN=<mg_package_standin> -DMG_WORK=<dir>
#         -P tests/repo_check/drivers/r6-281-install-without-python.cmake
cmake_minimum_required(VERSION 3.25)
foreach(_v MG_ROOT MG_TOOL MG_STANDIN MG_WORK)
    if(NOT DEFINED ${_v})
        message(FATAL_ERROR "${_v} is required")
    endif()
endforeach()
set(FIX "${MG_ROOT}/tests/repo_check/r6-281")
set(GOLD "${FIX}/golden")
set(_problems "")
macro(problem text)
    list(APPEND _problems "${text}")
    message("FAIL: ${text}")
endmacro()
function(same_file got want label)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E compare_files "${got}" "${want}" RESULT_VARIABLE _rc)
    if(NOT _rc EQUAL 0)
        set(_problems "${_problems};${label}: ${got} differs from ${want}" PARENT_SCOPE)
        message("FAIL: ${label}: ${got} differs from ${want}")
    else()
        message("same bytes: ${label}")
    endif()
endfunction()

# 1. PATH = the CMake program folder plus the system folder only (FR-008); Python variables unset; then proven
#    absent. The launch checks of cmake/check_package.cmake set their own PATH (package bin, System32, SystemRoot).
if(CMAKE_HOST_WIN32)
    set(_sep ";")
else()
    set(_sep ":")
endif()
get_filename_component(_cmake_dir "${CMAKE_COMMAND}" DIRECTORY)
file(TO_NATIVE_PATH "${_cmake_dir}" _cmake_dir_native)
if(CMAKE_HOST_WIN32)
    if(DEFINED ENV{SystemRoot} AND NOT "$ENV{SystemRoot}" STREQUAL "")
        file(TO_CMAKE_PATH "$ENV{SystemRoot}" _sysroot)
    else()
        set(_sysroot "C:/Windows")
    endif()
    file(TO_NATIVE_PATH "${_sysroot}/System32" _system_native)
else()
    set(_system_native "/usr/bin${_sep}/bin")
endif()
set(ENV{PATH} "${_cmake_dir_native}${_sep}${_system_native}")
unset(ENV{PYTHONHOME})
unset(ENV{PYTHONPATH})
find_program(_py NAMES python python3 py PATHS ENV PATH NO_DEFAULT_PATH NO_CACHE)
if(_py)
    problem("Python still reachable on PATH: ${_py}")
else()
    message("python on PATH: none (PATH = CMake folder and the system folder)")
endif()

# 2. The synthetic package (every file holds "synthetic <path>", as in make_golden.py).
file(REMOVE_RECURSE "${MG_WORK}")
file(MAKE_DIRECTORY "${MG_WORK}")
file(STRINGS "${FIX}/package-files.txt" _files)
foreach(_rel IN LISTS _files)
    file(WRITE "${MG_WORK}/pkg/${_rel}" "synthetic ${_rel}")
endforeach()

# 3. Install-time attribution page: the install(CODE) step of cmake/MidiGenesisInstall.cmake runs this script.
execute_process(COMMAND "${CMAKE_COMMAND}" "-DMG_QT_ATTRIBUTION_TOOL=${MG_TOOL}" "-DMG_QT_DOCS=${FIX}/qt-docs/Qt-6.11.1"
                        "-DMG_QT_PACKAGE=${MG_WORK}/pkg" "-DMG_QT_ROOT=${MG_ROOT}" -P "${MG_ROOT}/cmake/qt_attribution.cmake"
                RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 0)
    problem("cmake/qt_attribution.cmake exited ${_rc}")
endif()
same_file("${MG_WORK}/pkg/share/midigenesis/licenses/Qt-third-party-attributions.html" "${GOLD}/Qt-third-party-attributions.html"
          "attribution page")

# 4. Package check and report (manifest).
execute_process(COMMAND "${CMAKE_COMMAND}" "-DMG_PKG_TOOL=${MG_TOOL}" -DMG_PKG_PREFIX=pkg -DMG_PKG_MANIFEST=manifest.json
                        -P "${MG_ROOT}/cmake/check_package.cmake"
                WORKING_DIRECTORY "${MG_WORK}" RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _out)
message("${_out}")
if(NOT _rc EQUAL 0 OR NOT _out MATCHES "problems: 0")
    problem("check_package.cmake on the package exited ${_rc}")
endif()
same_file("${MG_WORK}/manifest.json" "${GOLD}/manifest.json" "package report")

# 5. SBOM of the package (fixed creation time, the fixture repository as source).
execute_process(COMMAND "${MG_TOOL}" sbom --root "${FIX}/repo" --package pkg --created 2026-01-01T00:00:00Z --out package.spdx.json
                WORKING_DIRECTORY "${MG_WORK}" RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _out)
message("${_out}")
if(NOT _rc EQUAL 0)
    problem("mg_repo_check sbom exited ${_rc}")
endif()
same_file("${MG_WORK}/package.spdx.json" "${GOLD}/package.spdx.json" "SBOM")

# 5b. MG-133, MG-856: what the SBOM command must refuse, on the same small package and repository (its own self-test walks
#     the whole repository for each case and takes too long for the gate).
function(refused_sbom label root package want_rc)  # the remaining arguments: texts the person must see
    execute_process(COMMAND "${MG_TOOL}" sbom --root "${root}" --package "${package}" --created 2026-01-01T00:00:00Z
                            --out refused.spdx.json
                    WORKING_DIRECTORY "${MG_WORK}" RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _out)
    if(NOT _rc EQUAL want_rc)
        problem("SBOM, ${label}: exit ${_rc}, want ${want_rc}")
    endif()
    foreach(_text IN LISTS ARGN)
        string(FIND "${_out}" "${_text}" _at)
        if(_at EQUAL -1)
            problem("SBOM, ${label}: the output does not say '${_text}'")
        endif()
    endforeach()
    set(_problems "${_problems}" PARENT_SCOPE)
endfunction()
foreach(_file mystery.dll player.sf2 model.safetensors)
    file(REMOVE_RECURSE "${MG_WORK}/odd")
    file(COPY "${MG_WORK}/pkg/" DESTINATION "${MG_WORK}/odd")
    file(WRITE "${MG_WORK}/odd/bin/${_file}" "synthetic")
    refused_sbom("a package with ${_file}" "${FIX}/repo" odd 1 "UNRESOLVED" "bin/${_file}" "HOLD DISTRIBUTION")
endforeach()
file(COPY "${FIX}/repo/" DESTINATION "${MG_WORK}/copied-repo")
set(_foreign "GNU General")  # in two parts, so that this file itself holds no foreign license text
file(WRITE "${MG_WORK}/copied-repo/src/copied.cpp" "// licensed under the ${_foreign} Public License\n")
refused_sbom("a source file under another license" "${MG_WORK}/copied-repo" pkg 1 "UNRESOLVED" "src/copied.cpp" "HOLD DISTRIBUTION")
refused_sbom("no package folder" "${FIX}/repo" no-such-package 2 "package directory not found: no-such-package")

# 6. ZIP: one top-level folder passes with the same report (source = the zip argument); two folders and an unsafe
#    member are refused.
file(COPY "${MG_WORK}/pkg/" DESTINATION "${MG_WORK}/zipsrc/MidiGenesis-test")
execute_process(COMMAND "${CMAKE_COMMAND}" -E tar cf "${MG_WORK}/pkg.zip" --format=zip MidiGenesis-test
                WORKING_DIRECTORY "${MG_WORK}/zipsrc")
execute_process(COMMAND "${CMAKE_COMMAND}" "-DMG_PKG_TOOL=${MG_TOOL}" -DMG_PKG_ZIP=pkg.zip "-DMG_PKG_WORK=${MG_WORK}/zipx"
                        -DMG_PKG_MANIFEST=zipmanifest.json -P "${MG_ROOT}/cmake/check_package.cmake"
                WORKING_DIRECTORY "${MG_WORK}" RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _out)
if(NOT _rc EQUAL 0 OR NOT _out MATCHES "problems: 0")
    problem("check_package.cmake on a one-folder zip exited ${_rc}: ${_out}")
endif()
file(READ "${GOLD}/manifest.json" _want)
string(REPLACE "\"source\": \"pkg\"" "\"source\": \"pkg.zip\"" _want "${_want}")
file(READ "${MG_WORK}/zipmanifest.json" _got)
if(NOT _got STREQUAL _want)
    problem("zip report differs from the golden report (source pkg.zip)")
endif()
if(EXISTS "${MG_WORK}/zipx")
    problem("zip work folder not removed")
endif()
file(COPY "${MG_WORK}/pkg/share/" DESTINATION "${MG_WORK}/zipsrc/Second")
execute_process(COMMAND "${CMAKE_COMMAND}" -E tar cf "${MG_WORK}/two.zip" --format=zip MidiGenesis-test Second
                WORKING_DIRECTORY "${MG_WORK}/zipsrc")
execute_process(COMMAND "${CMAKE_COMMAND}" "-DMG_PKG_TOOL=${MG_TOOL}" -DMG_PKG_ZIP=two.zip "-DMG_PKG_WORK=${MG_WORK}/zipx2"
                        -P "${MG_ROOT}/cmake/check_package.cmake"
                WORKING_DIRECTORY "${MG_WORK}" RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _out)
if(NOT _rc EQUAL 1 OR NOT _out MATCHES "FAIL: zip must contain exactly one top-level directory")
    problem("two-folder zip not refused (exit ${_rc}): ${_out}")
endif()
file(WRITE "${MG_WORK}/evil/outside.txt" "outside")
file(MAKE_DIRECTORY "${MG_WORK}/evil/inner")
execute_process(COMMAND "${CMAKE_COMMAND}" -E tar cf "${MG_WORK}/evil.zip" --format=zip ../outside.txt
                WORKING_DIRECTORY "${MG_WORK}/evil/inner")
execute_process(COMMAND "${CMAKE_COMMAND}" -E tar tf "${MG_WORK}/evil.zip" OUTPUT_VARIABLE _members)
if(_members MATCHES "\\.\\./outside\\.txt")
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DMG_PKG_TOOL=${MG_TOOL}" -DMG_PKG_ZIP=evil.zip "-DMG_PKG_WORK=${MG_WORK}/zipx3"
                            -P "${MG_ROOT}/cmake/check_package.cmake"
                    WORKING_DIRECTORY "${MG_WORK}" RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _out)
    if(NOT _rc EQUAL 1 OR NOT _out MATCHES "FAIL: unsafe path in zip: \\.\\./outside\\.txt" OR EXISTS "${MG_WORK}/zipx3")
        problem("unsafe zip member not refused before extraction (exit ${_rc}): ${_out}")
    else()
        message("unsafe zip member refused")
    endif()
else()
    message("unsafe zip member: archiver stored '${_members}' (no '..' member to test)")
endif()

# 7. Clean-PATH launch checks with the stand-in in place of every planned program (--no-gui skips the studio).
file(COPY "${MG_WORK}/pkg/" DESTINATION "${MG_WORK}/launch")
execute_process(COMMAND "${MG_TOOL}" check-package "${MG_WORK}/launch" --launch-plan OUTPUT_VARIABLE _plan RESULT_VARIABLE _rc)
string(REPLACE "\r" "" _plan "${_plan}")
string(REPLACE "\n" ";" _plan "${_plan}")
foreach(_line IN LISTS _plan)
    if(_line STREQUAL "")
        continue()
    endif()
    string(REPLACE "\t" ";" _fields "${_line}")
    list(GET _fields 1 _exe)
    file(COPY_FILE "${MG_STANDIN}" "${MG_WORK}/launch/bin/${_exe}")
endforeach()
set(ENV{MG_STANDIN_LOG} "${MG_WORK}/standin.log")
set(ENV{QT_PLUGIN_PATH} "${MG_WORK}/not-used")
execute_process(COMMAND "${CMAKE_COMMAND}" "-DMG_PKG_TOOL=${MG_TOOL}" -DMG_PKG_PREFIX=launch -DMG_PKG_LAUNCH=ON -DMG_PKG_NO_GUI=ON
                        -DMG_PKG_MANIFEST=launch.json -P "${MG_ROOT}/cmake/check_package.cmake"
                WORKING_DIRECTORY "${MG_WORK}" RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _out)
message("${_out}")
if(NOT _rc EQUAL 0 OR NOT _out MATCHES "'command': \\['midigenesis_visualhost.exe'\\], 'exit_code': 2" OR _out MATCHES "studio")
    problem("clean-PATH launch with stand-ins exited ${_rc}")
endif()
file(READ "${MG_WORK}/standin.log" _log_text)
string(REPLACE ";" "|" _log_text "${_log_text}")  # PATH separators would split the CMake list
string(REPLACE "\r" "" _log_text "${_log_text}")
string(REPLACE "\n" ";" _log "${_log_text}")
list(FILTER _log EXCLUDE REGEX "^$")
list(LENGTH _log _starts)
file(TO_NATIVE_PATH "${MG_WORK}/launch/bin" _bin_native)
string(REPLACE "\\" "/" _bin_cmp "${_bin_native}")
set(_bad_path OFF)
foreach(_entry IN LISTS _log)
    string(REPLACE "\\" "/" _entry_cmp "${_entry}")
    string(TOLOWER "${_entry_cmp}" _entry_low)
    string(TOLOWER "${_bin_cmp}" _bin_low)
    # "<name>\t<arguments>\t<PATH>": the PATH holds exactly the package bin, System32 and SystemRoot.
    string(FIND "${_entry_low}" "\t" _tab REVERSE)
    math(EXPR _tab "${_tab} + 1")
    string(SUBSTRING "${_entry_low}" ${_tab} -1 _launch_path)
    if(CMAKE_HOST_WIN32)
        set(_launch_sep "|")
    else()
        set(_launch_sep ":")
    endif()
    string(REPLACE "${_launch_sep}" ";" _launch_dirs "${_launch_path}")
    list(LENGTH _launch_dirs _ndirs)
    list(GET _launch_dirs 0 _first)
    if(NOT _ndirs EQUAL 3 OR NOT _first STREQUAL _bin_low)
        set(_bad_path ON)
        message("FAIL: launch PATH ${_launch_path}")
    endif()
endforeach()
if(NOT _starts EQUAL 6 OR _bad_path)
    problem("stand-in starts ${_starts} (want 6) or a launch PATH not limited to the package bin and system folders")
endif()
file(REMOVE "${MG_WORK}/standin.log")
set(ENV{MG_STANDIN_FAIL} "midigenesis_ws")
execute_process(COMMAND "${CMAKE_COMMAND}" "-DMG_PKG_TOOL=${MG_TOOL}" -DMG_PKG_PREFIX=launch -DMG_PKG_LAUNCH=ON -DMG_PKG_NO_GUI=ON
                        -P "${MG_ROOT}/cmake/check_package.cmake"
                WORKING_DIRECTORY "${MG_WORK}" RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _out)
unset(ENV{MG_STANDIN_FAIL})
if(NOT _rc EQUAL 1 OR NOT _out MATCHES "FAIL: midigenesis_ws.exe --version exited 3: standin failure")
    problem("unexpected launch exit not reported (exit ${_rc}): ${_out}")
endif()

list(FILTER _problems EXCLUDE REGEX "^$")
list(LENGTH _problems _n)
if(_n GREATER 0)
    message(FATAL_ERROR "install without python: ${_n} problem(s)")
endif()
message("install without python: OK")
