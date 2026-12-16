# MG-976..982 (the platform plan) recorded inputs of the fixture-fed entry tests, packed per entry (owner 2026-12-09, "Repack
# before the gate"; cmake/pack_recorded.cmake). tests/r6/recorded-archives.json lists each tests/r6/eNN/recorded.tar.gz
# with its sha256 and byte size; tests/r6/eNN/recorded/manifest.json stays a plain tracked file listing every packed
# file with its sha256.
#
# mg_r6_recorded_extract(ROOT <repo root> BINARY_DIR <build root> ENTRY <eNN> SHA256 <hex> BYTES <n> [ARCHIVE <file>])
#   Checks the archive's size and sha256 BEFORE anything is extracted (FATAL_ERROR naming the entry on a mismatch;
#   nothing is extracted), then extracts it into <BINARY_DIR>/r6-recorded/<eNN> only (the destination must lie under
#   BINARY_DIR, never under the source tree), copies recorded/manifest.json beside the extracted files and writes the
#   stamp <BINARY_DIR>/r6-recorded/<eNN>.stamp (the archive sha256). An unchanged archive with a matching stamp is not
#   extracted again; a changed one replaces the folder. The tests read the folder as before (r7e::recordedRoot()) and
#   check every file against the manifest's sha256 on every load.
# mg_r6_recorded_extract_all(ROOT <repo root> BINARY_DIR <build root>): every row of the archive list.
# Usable from configure and from cmake -P (governance.r7_recorded_archives plants a tampered copy).
cmake_minimum_required(VERSION 3.25)
include_guard(GLOBAL)

function(mg_r6_recorded_extract)
    cmake_parse_arguments(PARSE_ARGV 0 X "" "ROOT;BINARY_DIR;ENTRY;SHA256;BYTES;ARCHIVE" "")
    foreach(_k ROOT BINARY_DIR ENTRY SHA256 BYTES)
        if(NOT X_${_k} AND NOT X_${_k} STREQUAL "0")
            message(FATAL_ERROR "mg_r6_recorded_extract: ${_k} is required")
        endif()
    endforeach()
    if(NOT X_ENTRY MATCHES "^e[0-9][0-9]$")
        message(FATAL_ERROR "mg_r6_recorded_extract: entry '${X_ENTRY}' is not eNN")
    endif()
    if(NOT X_ARCHIVE)
        set(X_ARCHIVE "${X_ROOT}/tests/r6/${X_ENTRY}/recorded.tar.gz")
    endif()
    get_filename_component(_bin "${X_BINARY_DIR}" ABSOLUTE)
    get_filename_component(_src "${X_ROOT}" ABSOLUTE)
    set(_dest "${_bin}/r6-recorded/${X_ENTRY}")
    cmake_path(IS_PREFIX _bin "${_dest}" NORMALIZE _in_bin)
    if(NOT _in_bin)
        message(FATAL_ERROR "recorded archive ${X_ENTRY}: destination ${_dest} is not under the build tree ${_bin}")
    endif()
    # A build tree inside the source tree is allowed (build/), but never a destination in the tracked tests/ folder.
    cmake_path(IS_PREFIX _src "${_dest}" NORMALIZE _in_src)
    if(_in_src)
        cmake_path(RELATIVE_PATH _dest BASE_DIRECTORY "${_src}" OUTPUT_VARIABLE _rel)
        if(_rel MATCHES "^(tests|src|include|tools|cmake|scripts|docs|specs)(/|$)")
            message(FATAL_ERROR "recorded archive ${X_ENTRY}: destination ${_dest} lies in the source folder ${_rel}")
        endif()
    endif()
    if(NOT EXISTS "${X_ARCHIVE}")
        message(FATAL_ERROR "recorded archive ${X_ENTRY}: ${X_ARCHIVE} is missing")
    endif()
    file(SIZE "${X_ARCHIVE}" _size)
    file(SHA256 "${X_ARCHIVE}" _sha)
    if(NOT _size EQUAL X_BYTES OR NOT _sha STREQUAL X_SHA256)
        message(FATAL_ERROR "recorded archive ${X_ENTRY}: ${X_ARCHIVE} has sha256 ${_sha} (${_size} bytes), "
                            "tests/r6/recorded-archives.json lists ${X_SHA256} (${X_BYTES} bytes); nothing extracted")
    endif()
    set(_stamp "${_bin}/r6-recorded/${X_ENTRY}.stamp")
    set(_old "")
    if(EXISTS "${_stamp}" AND IS_DIRECTORY "${_dest}")
        file(READ "${_stamp}" _old)
    endif()
    if(NOT _old STREQUAL _sha)
        file(REMOVE_RECURSE "${_dest}")
        file(REMOVE "${_stamp}")
        file(MAKE_DIRECTORY "${_dest}")
        file(ARCHIVE_EXTRACT INPUT "${X_ARCHIVE}" DESTINATION "${_dest}")
        file(WRITE "${_stamp}" "${_sha}")
    endif()
    set(_man "${_src}/tests/r6/${X_ENTRY}/recorded/manifest.json")
    if(EXISTS "${_man}")
        file(COPY_FILE "${_man}" "${_dest}/manifest.json" ONLY_IF_DIFFERENT)
    else()
        file(REMOVE "${_dest}/manifest.json")
    endif()
endfunction()

function(mg_r6_recorded_extract_all)
    cmake_parse_arguments(PARSE_ARGV 0 X "" "ROOT;BINARY_DIR" "")
    set(_list "${X_ROOT}/tests/r6/recorded-archives.json")
    file(READ "${_list}" _doc)
    string(JSON _n LENGTH "${_doc}" archives)
    math(EXPR _last "${_n} - 1")
    foreach(_i RANGE ${_last})
        string(JSON _e GET "${_doc}" archives ${_i} entry)
        string(JSON _f GET "${_doc}" archives ${_i} file)
        string(JSON _h GET "${_doc}" archives ${_i} sha256)
        string(JSON _b GET "${_doc}" archives ${_i} bytes)
        mg_r6_recorded_extract(ROOT "${X_ROOT}" BINARY_DIR "${X_BINARY_DIR}" ENTRY "${_e}" SHA256 "${_h}" BYTES "${_b}"
                               ARCHIVE "${X_ROOT}/${_f}")
        if(COMMAND set_property AND CMAKE_SCRIPT_MODE_FILE STREQUAL "")
            set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${X_ROOT}/${_f}"
                         "${X_ROOT}/tests/r6/${_e}/recorded/manifest.json")
        endif()
    endforeach()
    if(CMAKE_SCRIPT_MODE_FILE STREQUAL "")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_list}")
    endif()
endfunction()
