# MG-1035 (R8F25-AC02): one-time generator of a native fixture data file. Reads every file below DIR (a recorded entry
# folder extracted from its archive, e.g. <build>/r6-recorded/e07, which holds the tracked manifest.json too) and writes
# OUT, a C++ include with one {path, bytes} row per file as escaped string literals (one literal piece per line, so
# carriage returns, quotes, backslashes and non-ASCII bytes survive any checkout's line endings). The writer program
# writes these bytes back exactly; its native test compares each written file with the tracked manifest's sha256, so
# the data stays bound to the archive (tests/r6/recorded-archives.json).
#
#   cmake -DDIR=<folder> -DOUT=tests/fixtures/native/e07_fixture_data.inc -DSOURCE=<text> -P gen_fixture_data.cmake
cmake_minimum_required(VERSION 3.25)
foreach(v DIR OUT SOURCE)
    if(NOT ${v})
        message(FATAL_ERROR "gen_fixture_data: ${v} is required")
    endif()
endforeach()
file(GLOB_RECURSE _files LIST_DIRECTORIES false RELATIVE "${DIR}" "${DIR}/*")
list(SORT _files)
set(_out "// Generated once by tests/fixtures/native/gen_fixture_data.cmake (MG-1035) from ${SOURCE}.\n")
string(APPEND _out "// Each row: path below the recorded folder, exact bytes. Do not edit by hand; regenerate from the archive.\n")
set(_n 0)
foreach(_f IN LISTS _files)
    file(READ "${DIR}/${_f}" _hex HEX)
    string(REGEX MATCHALL ".." _bytes "${_hex}")
    # C escapes are written as bracket arguments, so CMake applies no escape processing to them. A line feed ends the
    # literal piece and the next line starts a new one (adjacent literals concatenate).
    set(_lit [=["]=])
    foreach(_b IN LISTS _bytes)
        if(_b STREQUAL "0a")
            string(APPEND _lit [=[\n"
    "]=])
        elseif(_b STREQUAL "0d")
            string(APPEND _lit [=[\r]=])
        elseif(_b STREQUAL "09")
            string(APPEND _lit [=[\t]=])
        elseif(_b STREQUAL "22")
            string(APPEND _lit [=[\"]=])
        elseif(_b STREQUAL "5c")
            string(APPEND _lit [=[\\]=])
        elseif(_b STREQUAL "3f")
            string(APPEND _lit [=[\?]=])  # no trigraphs
        else()
            math(EXPR _v "0x${_b}")
            if(_v GREATER_EQUAL 32 AND _v LESS 127)
                string(ASCII ${_v} _c)
                string(APPEND _lit "${_c}")
            else()
                math(EXPR _d2 "${_v} / 64")
                math(EXPR _d1 "(${_v} / 8) % 8")
                math(EXPR _d0 "${_v} % 8")
                string(APPEND _lit [=[\]=] "${_d2}${_d1}${_d0}")
            endif()
        endif()
    endforeach()
    string(APPEND _lit [=["]=])
    # a file ending in a line feed leaves an empty last piece
    string(REGEX REPLACE "\n    \"\"$" "" _lit "${_lit}")
    list(LENGTH _bytes _nb)
    string(APPEND _out "{\"${_f}\", ${_nb}, ${_lit}},\n")
    math(EXPR _n "${_n} + 1")
endforeach()
file(WRITE "${OUT}" "${_out}")
message(STATUS "gen_fixture_data: ${_n} files -> ${OUT}")
