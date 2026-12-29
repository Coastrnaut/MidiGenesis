# MG-987 ledger_cpp.r7_portable: the ledger tool has no operating-system branch of its own. Every .cpp/.h under the
# scanned tool folders is searched for `_WIN32`, the Windows SDK header (its pattern assembled from pieces, as in
# negative.cmake) and a direct C runtime pipe call (`popen(`, `_popen(`, `_wpopen(`) outside line comments; the
# platform answers come from the seam (include/midigenesis/core/platform.h).
# A self-test first plants one of each (`#if defined(_WIN32)`, the header, a pipe call) in a scratch copy of one scanned
# file and requires the scan to find all three.
# tools/job_run is scanned too since it moved onto the seam (mg::platform::runOwnedTree, after chore C23).
# Usage: cmake -DREPO=<repo> -DSCRATCH=<dir> -P tests/ledger_cpp/r7_portable.cmake
cmake_minimum_required(VERSION 3.25)
if(NOT DEFINED REPO OR NOT DEFINED SCRATCH)
    message(FATAL_ERROR "usage: -DREPO=<repo> -DSCRATCH=<dir>")
endif()
set(_folders tools/ledger tools/job_run)

# _scan(<out count var> <base dir> <files...>): prints DEFECT lines, returns the number of hits.
function(_scan out base)
    set(hits 0)
    foreach(f IN LISTS ARGN)
        file(READ "${f}" text)
        # Keep the line list intact: CMake list separators and brackets are replaced before splitting.
        string(REPLACE ";" "<sc>" text "${text}")
        string(REPLACE "[" "<lb>" text "${text}")
        string(REPLACE "]" "<rb>" text "${text}")
        string(REPLACE "\r" "" text "${text}")
        string(REPLACE "\n" ";" lines "${text}")
        file(RELATIVE_PATH rel "${base}" "${f}")
        set(n 0)
        foreach(line IN LISTS lines)
            math(EXPR n "${n} + 1")
            string(FIND "${line}" "//" c)
            if(c GREATER_EQUAL 0)
                string(SUBSTRING "${line}" 0 ${c} line)
            endif()
            set(pat "")
            if(line MATCHES "_WIN32")
                set(pat "_WIN32")
            elseif(line MATCHES "[Ww][Ii][Nn][Dd][Oo][Ww][Ss]\\.[Hh]")
                set(pat "windows")
                string(APPEND pat ".h")
            elseif(line MATCHES "(^|[^A-Za-z0-9_])(_?w?popen)[ \t]*\\(")
                set(pat "${CMAKE_MATCH_2}(")
            endif()
            if(NOT pat STREQUAL "")
                message("DEFECT ${rel}:${n} ${pat}")
                math(EXPR hits "${hits} + 1")
            endif()
        endforeach()
    endforeach()
    set(${out} ${hits} PARENT_SCOPE)
endfunction()

set(_files "")
foreach(d IN LISTS _folders)
    file(GLOB_RECURSE _found LIST_DIRECTORIES false "${REPO}/${d}/*.cpp" "${REPO}/${d}/*.h")
    list(APPEND _files ${_found})
endforeach()
list(SORT _files)
list(LENGTH _files _nfiles)
if(_nfiles EQUAL 0)
    message(FATAL_ERROR "r7_portable: no source files found under ${_folders}")
endif()

# self-test
file(REMOVE_RECURSE "${SCRATCH}")
file(MAKE_DIRECTORY "${SCRATCH}/planted")
list(GET _files 0 _first)
get_filename_component(_name "${_first}" NAME)
file(READ "${_first}" _body)
set(_header "windows")
string(APPEND _header ".h")
file(WRITE "${SCRATCH}/planted/${_name}" "${_body}\n#if defined(_WIN32)\n#endif\n// _WIN32 in a comment is not a hit\n"
     "#include <${_header}>\nauto* pipe = _popen(name, mode);\n")
_scan(_planted "${SCRATCH}" "${SCRATCH}/planted/${_name}")
if(NOT _planted EQUAL 3)
    message(FATAL_ERROR "r7_portable: self-test expected 3 planted defects, found ${_planted}")
endif()

_scan(_real "${REPO}" ${_files})
if(_real GREATER 0)
    message(FATAL_ERROR "r7_portable: ${_real} platform branch(es) in ${_folders} (use the seam)")
endif()
message("r7_portable: OK (${_nfiles} files, self-test detected the 3 planted defects)")
