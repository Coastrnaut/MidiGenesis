# RP-180 #7 regression.x1_census_negative: planted negative for regression.x1_census (tests/cmake/x1_census.cmake).
# Copies the committed table with two planted changes, runs the census against the copy and requires that it fails
# with exactly these two defects:
#   - the SMF hash of the first compile row is changed (a MIDI byte change must fail the census), and
#   - the input hash of the first generate row is changed (a changed brief or fixture must fail it too).
# Usage: cmake -DMG=<midigenesis> -DROOT=<source dir> -DTABLE=<hashes.tsv> -DWORK=<dir> -DCENSUS=<x1_census.cmake> -P this
cmake_minimum_required(VERSION 3.25)

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
file(STRINGS "${TABLE}" lines)

# flip(<hex>): the same hash with its last digit changed.
function(flip hex out_var)
    string(REGEX MATCH ".$" last "${hex}")
    if(last STREQUAL "0")
        set(repl "1")
    else()
        set(repl "0")
    endif()
    string(REGEX REPLACE ".$" "${repl}" hex "${hex}")
    set(${out_var} "${hex}" PARENT_SCOPE)
endfunction()

set(text "")
set(planted_out "")
set(planted_in "")
foreach(line IN LISTS lines)
    string(REGEX REPLACE "\r$" "" line "${line}")
    if(planted_out STREQUAL "" AND line MATCHES "^(compile\t([^\t]+)\t([0-9]+))\t([0-9a-f]+)\t([0-9a-f]+)$")
        flip("${CMAKE_MATCH_5}" bad)
        string(REPLACE "\t" " " planted_out "${CMAKE_MATCH_1}")
        set(line "${CMAKE_MATCH_1}\t${CMAKE_MATCH_4}\t${bad}")
    elseif(planted_in STREQUAL "" AND line MATCHES "^(generate\t([^\t]+)\t([0-9]+))\t([0-9a-f]+)\t([0-9a-f]+)$")
        flip("${CMAKE_MATCH_4}" bad)
        string(REPLACE "\t" " " planted_in "${CMAKE_MATCH_1}")
        set(line "${CMAKE_MATCH_1}\t${bad}\t${CMAKE_MATCH_5}")
    endif()
    string(APPEND text "${line}\n")
endforeach()
if(planted_out STREQUAL "" OR planted_in STREQUAL "")
    message(FATAL_ERROR "x1_census negative: the table has no compile or no generate row to plant into")
endif()
file(WRITE "${WORK}/planted.tsv" "${text}")

execute_process(COMMAND "${CMAKE_COMMAND}" "-DMG=${MG}" "-DROOT=${ROOT}" "-DTABLE=${WORK}/planted.tsv"
        "-DWORK=${WORK}/run" -P "${CENSUS}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 900)
set(all "${out}${err}")
set(FAILS 0)
if(rc EQUAL 0)
    message("FAIL the census passed on a planted table")
    math(EXPR FAILS "${FAILS} + 1")
endif()
string(REGEX MATCHALL "(MISMATCH|MISSING|EXTRA|MALFORMED|RUNFAIL) [^\n]*" defects "${all}")
list(LENGTH defects n)
if(NOT n EQUAL 2)
    message("FAIL expected exactly 2 defect lines, got ${n}: ${defects}")
    math(EXPR FAILS "${FAILS} + 1")
endif()
string(REPLACE "\t" " " all "${all}")
foreach(want "MISMATCH output ${planted_out}:" "MISMATCH input ${planted_in}:" "x1_census: 2 defect\\(s\\)")
    if(NOT all MATCHES "${want}")
        message("FAIL missing '${want}' in the census output:\n${all}")
        math(EXPR FAILS "${FAILS} + 1")
    endif()
endforeach()

# MG-1118: a copy root holding only the census inputs (the three lab fixture folders and the briefs fixture, no
# docs/lab/paper) must pass, so the census reads no working-tree paper file; a briefs copy with one changed byte must be
# refused by the sha256 guard before any command runs.
set(copy "${WORK}/copy-root")
file(MAKE_DIRECTORY "${copy}/docs/lab" "${copy}/tests/fixtures/x1_census")
foreach(dir ep-pilot songs songs2)
    file(COPY "${ROOT}/docs/lab/${dir}" DESTINATION "${copy}/docs/lab")
endforeach()
file(COPY "${ROOT}/tests/fixtures/x1_census/briefs.json" DESTINATION "${copy}/tests/fixtures/x1_census")
execute_process(COMMAND "${CMAKE_COMMAND}" "-DMG=${MG}" "-DROOT=${copy}" "-DTABLE=${TABLE}" "-DWORK=${WORK}/copy-run"
        -P "${CENSUS}"
    RESULT_VARIABLE crc OUTPUT_VARIABLE cout ERROR_VARIABLE cerr TIMEOUT 900)
if(NOT crc EQUAL 0 OR NOT "${cout}${cerr}" MATCHES "x1_census: OK 132 outputs")
    message("FAIL the census on a copy root without docs/lab/paper did not pass: ${cout}${cerr}")
    math(EXPR FAILS "${FAILS} + 1")
endif()
file(READ "${copy}/tests/fixtures/x1_census/briefs.json" _b)
string(REGEX REPLACE "^\\{" "[" _b "${_b}")
file(WRITE "${copy}/tests/fixtures/x1_census/briefs.json" "${_b}")
execute_process(COMMAND "${CMAKE_COMMAND}" "-DMG=${MG}" "-DROOT=${copy}" "-DTABLE=${TABLE}" "-DWORK=${WORK}/byte-run"
        -P "${CENSUS}"
    RESULT_VARIABLE brc OUTPUT_VARIABLE bout ERROR_VARIABLE berr TIMEOUT 900)
# message(FATAL_ERROR) wraps its text at the spaces, so a space of the message may come out as a line break and indent.
if(brc EQUAL 0 OR NOT "${bout}${berr}" MATCHES "x1_census: briefs sha256[ \n]+[0-9a-f]+ != pinned[ \n]+3b1a61af")
    message("FAIL a planted briefs byte was not refused by the sha256 guard: ${bout}${berr}")
    math(EXPR FAILS "${FAILS} + 1")
endif()
if(EXISTS "${WORK}/byte-run")
    file(GLOB _ran "${WORK}/byte-run/*")
    if(_ran)
        message("FAIL the census ran commands before refusing the planted briefs")
        math(EXPR FAILS "${FAILS} + 1")
    endif()
endif()
if(FAILS GREATER 0)
    message(FATAL_ERROR "x1_census negative: ${FAILS} failure(s)")
endif()
message("x1_census negative: OK (planted output change on ${planted_out}, input change on ${planted_in}, both reported; copy root passes; planted briefs byte refused)")
