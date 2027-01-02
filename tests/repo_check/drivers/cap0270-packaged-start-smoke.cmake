cmake_minimum_required(VERSION 3.25)
# CTest backlog.cap_0270.ac05_packaged_start_smoke (MG-1734, CAP-0270 AC-5; AC-8 merged into it): the packaged CLI and
# studio start from the zip without the Qt build tools, the CLI's --version exits 0 and the studio's window start
# (--smoke-test) runs with no loader error. The product run builds no package, so this proves the package check that the
# gate's zip-check step runs on the real zip, on a planted package: the synthetic file list of the package install check
# (tests/repo_check/r6-281/package-files.txt) with the stand-in (mg_package_standin) copied over every planned program.
#   1. the launch plan, with the GUI included, holds the CLI --version and the studio --smoke-test, both expecting 0;
#      with --no-gui the studio starts are left out. MG-2329: the studio starts a second time, with --smoke-roll --no-gl,
#      to draw its piano roll without OpenGL;
#   2. the clean-PATH launch on a zip of the package exits 0 while Qt variables and CMAKE_PREFIX_PATH are set in the
#      caller; the stand-in's start log shows each start once with PATH = package bin plus the two system folders;
#   3. a planted loader error (the studio stand-in exits 0xC0000135, "DLL not found") and a planted CLI --version
#      failure each make the check exit 1 with a FAIL line naming the start.
#      The FAIL line carries the status as a number and in words (MG-3785), and the program's stderr.
# The real package start stays in the gate's zip-check step, linux-ci and tests/macos/bundle_smoke.cmake. Offline; no
# real program starts and no window opens; everything is written under MG_WORK.
#
#   cmake -DMG_ROOT=<repo> -DMG_TOOL=<mg_repo_check> -DMG_STANDIN=<mg_package_standin> -DMG_WORK=<dir>
#         -P tests/repo_check/drivers/cap0270-packaged-start-smoke.cmake
foreach(_v MG_ROOT MG_TOOL MG_STANDIN MG_WORK)
    if(NOT DEFINED ${_v})
        message(FATAL_ERROR "${_v} is required")
    endif()
endforeach()
set(FIX "${MG_ROOT}/tests/repo_check/r6-281")
set(_problems "")
macro(problem text)
    list(APPEND _problems "${text}")
    message("FAIL: ${text}")
endmacro()

# The planted package: every file holds "synthetic <path>", plus the install-time attribution page the check requires.
file(REMOVE_RECURSE "${MG_WORK}")
file(MAKE_DIRECTORY "${MG_WORK}")
set(PKG "${MG_WORK}/zipsrc/MidiGenesis-0.1.0-win64")
file(STRINGS "${FIX}/package-files.txt" _files)
foreach(_rel IN LISTS _files)
    file(WRITE "${PKG}/${_rel}" "synthetic ${_rel}")
endforeach()
execute_process(COMMAND "${CMAKE_COMMAND}" "-DMG_QT_ATTRIBUTION_TOOL=${MG_TOOL}" "-DMG_QT_DOCS=${FIX}/qt-docs/Qt-6.11.1"
                        "-DMG_QT_PACKAGE=${PKG}" "-DMG_QT_ROOT=${MG_ROOT}" -P "${MG_ROOT}/cmake/qt_attribution.cmake"
                RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "cmake/qt_attribution.cmake exited ${_rc}")
endif()

# 1. The launch plan, GUI included and GUI skipped.
execute_process(COMMAND "${MG_TOOL}" check-package "${PKG}" --launch-plan OUTPUT_VARIABLE _plan RESULT_VARIABLE _rc)
string(REPLACE "\r" "" _plan "${_plan}")
message("launch plan (GUI included):\n${_plan}")
if(NOT _rc EQUAL 0)
    problem("check-package --launch-plan exited ${_rc}")
endif()
string(REPLACE "\n" ";" _plan_lines "${_plan}")
foreach(_want "0\tmidigenesis.exe\t--version" "0\tmidigenesis_studio.exe\t--smoke-test"
              "0\tmidigenesis_studio.exe\t--smoke-roll\t--no-gl")
    list(FIND _plan_lines "${_want}" _at)
    if(_at LESS 0)
        string(REPLACE "\t" " | " _show "${_want}")
        problem("launch plan lacks the line '${_show}'")
    endif()
endforeach()
execute_process(COMMAND "${MG_TOOL}" check-package "${PKG}" --launch-plan --no-gui OUTPUT_VARIABLE _plan_nogui RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 0 OR _plan_nogui MATCHES "midigenesis_studio" OR NOT _plan_nogui MATCHES "midigenesis\\.exe\t--version")
    problem("--no-gui plan (exit ${_rc}) should keep the CLI start and drop the studio: ${_plan_nogui}")
endif()

# The stand-in over every program of the GUI-included plan, then the zip (one top-level folder).
foreach(_line IN LISTS _plan_lines)
    if(_line STREQUAL "")
        continue()
    endif()
    string(REPLACE "\t" ";" _fields "${_line}")
    list(GET _fields 1 _exe)
    file(COPY_FILE "${MG_STANDIN}" "${PKG}/bin/${_exe}")
endforeach()
execute_process(COMMAND "${CMAKE_COMMAND}" -E tar cf "${MG_WORK}/package.zip" --format=zip MidiGenesis-0.1.0-win64
                WORKING_DIRECTORY "${MG_WORK}/zipsrc" RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "could not write the planted zip (exit ${_rc})")
endif()

# 2. The start from the zip with the Qt build tools pointed at from the caller's environment.
set(ENV{QT_PLUGIN_PATH} "${MG_WORK}/qt-build-tools/plugins")
set(ENV{QT_QPA_PLATFORM} "offscreen")
set(ENV{QTDIR} "${MG_WORK}/qt-build-tools")
set(ENV{CMAKE_PREFIX_PATH} "${MG_WORK}/qt-build-tools")
set(ENV{MG_STANDIN_LOG} "${MG_WORK}/standin.log")
unset(ENV{MG_STANDIN_FAIL})
unset(ENV{MG_STANDIN_FAIL_CODE})
execute_process(COMMAND "${CMAKE_COMMAND}" "-DMG_PKG_TOOL=${MG_TOOL}" "-DMG_PKG_ZIP=${MG_WORK}/package.zip"
                        "-DMG_PKG_WORK=${MG_WORK}/zipx" "-DMG_PKG_MANIFEST=${MG_WORK}/zip-manifest.json" -DMG_PKG_LAUNCH=ON
                        -P "${MG_ROOT}/cmake/check_package.cmake"
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _out)
message("zip launch: exit ${_rc}\n${_out}")
if(NOT _rc EQUAL 0)
    problem("the package check on the planted zip exited ${_rc}")
endif()
foreach(_want "'command': \\['midigenesis.exe', '--version'\\], 'exit_code': 0"
              "'command': \\['midigenesis_studio.exe', '--smoke-test'\\], 'exit_code': 0"
              "'command': \\['midigenesis_studio.exe', '--smoke-roll', '--no-gl'\\], 'exit_code': 0")
    if(NOT _out MATCHES "${_want}")
        problem("the check's launch report lacks ${_want}")
    endif()
endforeach()
if(EXISTS "${MG_WORK}/zip-manifest.json")
    file(READ "${MG_WORK}/zip-manifest.json" _manifest)
    if(NOT _manifest MATCHES "\"gui_launch_skipped\": false" OR NOT _manifest MATCHES "\"clean_path_launch\": true")
        problem("the package report does not say clean-PATH launch with the GUI included")
    endif()
else()
    problem("no package report written")
endif()
if(EXISTS "${MG_WORK}/zipx")
    problem("the extracted zip folder was left behind")
endif()

# The start log: one line per start, "<name>\t<arguments>\t<PATH>"; PATH = package bin, System32, SystemRoot.
if(EXISTS "${MG_WORK}/standin.log")
    file(READ "${MG_WORK}/standin.log" _log_text)
else()
    set(_log_text "")
endif()
string(REPLACE ";" "|" _log_text "${_log_text}")  # PATH separators would split the CMake list
string(REPLACE "\r" "" _log_text "${_log_text}")
string(REPLACE "\n" ";" _log "${_log_text}")
list(FILTER _log EXCLUDE REGEX "^$")
if(CMAKE_HOST_WIN32)
    set(_launch_sep "|")
else()
    set(_launch_sep ":")
endif()
# The studio's start has a profile of its own (MG-5234), so it is counted only with one.
foreach(_start "midigenesis\t--version\t" "midigenesis_studio\t--smoke-test --profile " "midigenesis_studio\t--smoke-roll --no-gl --profile ")
    set(_seen 0)
    foreach(_entry IN LISTS _log)
        string(FIND "${_entry}" "${_start}" _at)
        if(NOT _at EQUAL 0)
            continue()
        endif()
        math(EXPR _seen "${_seen} + 1")
        string(REPLACE "\\" "/" _entry_cmp "${_entry}")
        string(TOLOWER "${_entry_cmp}" _entry_low)
        string(FIND "${_entry_low}" "\t" _tab REVERSE)
        math(EXPR _tab "${_tab} + 1")
        string(SUBSTRING "${_entry_low}" ${_tab} -1 _launch_path)
        string(REPLACE "${_launch_sep}" ";" _launch_dirs "${_launch_path}")
        list(LENGTH _launch_dirs _ndirs)
        list(GET _launch_dirs 0 _first)
        if(NOT _ndirs EQUAL 3 OR NOT _first MATCHES "/zipx/midigenesis-0\\.1\\.0-win64/bin$")
            string(REPLACE "\t" " " _show "${_start}")
            problem("${_show} started with PATH ${_launch_path} (want the package bin plus two system folders)")
        endif()
        if(_launch_path MATCHES "qt-build-tools")
            problem("the Qt build tools were reachable on the launch PATH: ${_launch_path}")
        endif()
    endforeach()
    if(NOT _seen EQUAL 1)
        string(REPLACE "\t" " " _show "${_start}")
        problem("${_show} started ${_seen} times (want 1)")
    endif()
endforeach()

# 3. Planted failures: a loader error on the studio start, then a failing CLI --version.
file(REMOVE "${MG_WORK}/standin.log")
set(ENV{MG_STANDIN_FAIL} "midigenesis_studio")
set(ENV{MG_STANDIN_FAIL_CODE} "3221225781")
execute_process(COMMAND "${CMAKE_COMMAND}" "-DMG_PKG_TOOL=${MG_TOOL}" "-DMG_PKG_ZIP=${MG_WORK}/package.zip"
                        "-DMG_PKG_WORK=${MG_WORK}/zipx" -DMG_PKG_LAUNCH=ON -P "${MG_ROOT}/cmake/check_package.cmake"
                WORKING_DIRECTORY "${MG_WORK}" RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _out)
message("planted loader error: exit ${_rc}\n${_out}")
if(NOT _rc EQUAL 1 OR NOT _out MATCHES "FAIL: midigenesis_studio\\.exe --smoke-test exited 3221225781: standin failure \\[status 0xC0000135: a DLL it needs was not found\\]")
    problem("a loader error on the studio start was not reported (exit ${_rc})")
endif()
set(ENV{MG_STANDIN_FAIL} "midigenesis")
unset(ENV{MG_STANDIN_FAIL_CODE})
execute_process(COMMAND "${CMAKE_COMMAND}" "-DMG_PKG_TOOL=${MG_TOOL}" "-DMG_PKG_ZIP=${MG_WORK}/package.zip"
                        "-DMG_PKG_WORK=${MG_WORK}/zipx" -DMG_PKG_LAUNCH=ON -P "${MG_ROOT}/cmake/check_package.cmake"
                WORKING_DIRECTORY "${MG_WORK}" RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _out)
message("planted CLI failure: exit ${_rc}\n${_out}")
if(NOT _rc EQUAL 1 OR NOT _out MATCHES "FAIL: midigenesis\\.exe --version exited 3: standin failure")
    problem("a failing CLI --version was not reported (exit ${_rc})")
endif()
unset(ENV{MG_STANDIN_FAIL})

list(FILTER _problems EXCLUDE REGEX "^$")
list(LENGTH _problems _n)
if(_n GREATER 0)
    message(FATAL_ERROR "packaged start smoke: ${_n} problem(s)")
endif()
message("packaged start smoke: OK")
