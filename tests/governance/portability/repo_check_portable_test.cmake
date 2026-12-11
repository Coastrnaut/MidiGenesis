# MG-988 governance.r7_repo_check_portable: the repository checks moved onto the platform seam keep no `_WIN32`
# branch (the offline probe's two platform layers, offline_probe_os_windows.cpp and offline_probe_os_posix.cpp, are the
# only OS-specific files and are not scanned), and tools/repo_check/CMakeLists.txt picks exactly one layer per host.
# A planted `_WIN32` line in a scratch copy must be detected first (self-test). Line comments are not scanned. Usage:
#   cmake -DROOT=<repo> -DWORK=<dir> -P tests/governance/portability/repo_check_portable_test.cmake
cmake_minimum_required(VERSION 3.25)
if(NOT DEFINED ROOT OR NOT DEFINED WORK)
    message(FATAL_ERROR "usage: -DROOT=<repo> -DWORK=<dir>")
endif()
set(_files
    tools/repo_check/checks/performance_gate.cpp
    tools/repo_check/checks/perf_report.h
    tools/repo_check/checks/release_readiness.cpp
    tools/repo_check/checks/screenshot_inventory.cpp
    tools/repo_check/checks/ux_json.cpp
    tools/repo_check/checks/offline_probe.cpp)

# _scan(<base dir> <out hits> files...): "<rel>:<line>" for each `_WIN32` outside a // comment.
function(_scan base out)
    set(hits "")
    foreach(rel IN LISTS ARGN)
        if(NOT EXISTS "${base}/${rel}")
            list(APPEND hits "${rel}: missing")
            continue()
        endif()
        # Split by hand: file(STRINGS) drops empty lines, and CMake list separators and brackets in the source would
        # break the line list, so they are replaced first.
        file(READ "${base}/${rel}" text)
        string(REPLACE ";" "<sc>" text "${text}")
        string(REPLACE "[" "<lb>" text "${text}")
        string(REPLACE "]" "<rb>" text "${text}")
        string(REPLACE "\r" "" text "${text}")
        string(REPLACE "\n" ";" lines "${text}")
        set(i 0)
        foreach(l IN LISTS lines)
            math(EXPR i "${i} + 1")
            string(REGEX REPLACE "//.*$" "" code "${l}")
            if(code MATCHES "_WIN32")
                list(APPEND hits "${rel}:${i}")
            endif()
        endforeach()
    endforeach()
    set(${out} "${hits}" PARENT_SCOPE)
endfunction()

# Self-test: a planted copy.
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/tools/repo_check/checks")
file(READ "${ROOT}/tools/repo_check/checks/ux_json.cpp" _t)
file(WRITE "${WORK}/tools/repo_check/checks/ux_json.cpp" "${_t}\n// a comment naming _WIN32 is fine\n#ifdef _WIN32\n#endif\n")
_scan("${WORK}" _planted tools/repo_check/checks/ux_json.cpp)
list(LENGTH _planted _np)
if(NOT _np EQUAL 1)
    message(FATAL_ERROR "FAIL self-test: expected exactly the planted #ifdef line, got '${_planted}'")
endif()

# The real tree.
_scan("${ROOT}" _hits ${_files})
if(_hits)
    foreach(h IN LISTS _hits)
        message("DEFECT ${h} _WIN32")
    endforeach()
    message(FATAL_ERROR "FAIL r7_repo_check_portable: _WIN32 left in the moved checks")
endif()

# One offline-probe layer per host in tools/repo_check/CMakeLists.txt; both layers exist; the old file is gone.
file(READ "${ROOT}/tools/repo_check/CMakeLists.txt" _cm)
foreach(f offline_probe_os_windows.cpp offline_probe_os_posix.cpp)
    if(NOT EXISTS "${ROOT}/tools/repo_check/checks/${f}")
        message(FATAL_ERROR "FAIL missing tools/repo_check/checks/${f}")
    endif()
    if(NOT _cm MATCHES "${f}")
        message(FATAL_ERROR "FAIL tools/repo_check/CMakeLists.txt does not name ${f}")
    endif()
endforeach()
if(EXISTS "${ROOT}/tools/repo_check/checks/offline_probe_os.cpp")
    message(FATAL_ERROR "FAIL tools/repo_check/checks/offline_probe_os.cpp still exists (split into _windows/_posix)")
endif()
list(LENGTH _files _nf)
message("r7_repo_check_portable: OK (${_nf} files, self-test detected the planted defect)")
