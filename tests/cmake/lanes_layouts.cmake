# MG-3539 cli.lanes.layouts: the layout commands on files. cmake -DCLI=<midigenesis> -DWORK=<dir> -P lanes_layouts.cmake
cmake_minimum_required(VERSION 3.25)
set(PS_TEST lanes_layouts)
include("${CMAKE_CURRENT_LIST_DIR}/production_song.cmake")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

# lanes(<exit code> <text the output must hold> <arguments...>): sets `out` (normal and error output).
macro(lanes code text)
    execute_process(COMMAND "${CLI}" lanes ${ARGN} WORKING_DIRECTORY "${WORK}" RESULT_VARIABLE _rc OUTPUT_VARIABLE out ERROR_VARIABLE _err)
    string(APPEND out "${_err}")
    string(FIND "${out}" "${text}" _at)
    if(NOT _rc EQUAL ${code} OR _at EQUAL -1)
        message(FATAL_ERROR "lanes_layouts: ${ARGN}: exit ${_rc} (wanted ${code}), output lacks '${text}':\n${out}")
    endif()
endmacro()

lanes(0 "industrial-26	26 lanes" list)
lanes(0 "general-14	14 lanes" list)
lanes(0 "09 Picked bass" show industrial-26)
lanes(0 "wrote my.json" copy industrial-26 --out my.json --name my-set --title "My set")
lanes(0 "valid my-set lanes=26 warnings=0" check my.json)
lanes(0 "my-set	26 lanes" list --dir "${WORK}")

# The written form is the same from a file and from the program.
execute_process(COMMAND "${CLI}" lanes show "${WORK}/my.json" --json OUTPUT_FILE "${WORK}/shown.txt" RESULT_VARIABLE _rc)
file(READ "${WORK}/shown.txt" _shown)
string(REPLACE "\r\n" "\n" _shown "${_shown}")
file(READ "${WORK}/my.json" _file)
string(REPLACE "\r\n" "\n" _file "${_file}")
ps_check("show --json differs from the file" _shown STREQUAL _file)

# An existing file is kept unless replacing is asked for.
lanes(3 "exists" copy general-14 --out my.json)
lanes(0 "wrote other.json" copy general-14 --out other.json)
lanes(0 "wrote other.json" copy industrial-26 --out other.json --replace)

# One lane changes, the others do not.
lanes(0 "changed lane 12" set my.json --lane 12 --name "Left guitar" --range C1-E5)
file(READ "${WORK}/my.json" _after)
foreach(_i RANGE 25)
    string(JSON _lane_before GET "${_file}" lanes ${_i})
    string(JSON _lane_after GET "${_after}" lanes ${_i})
    if(_i EQUAL 11)
        string(JSON _name GET "${_lane_after}" name)
        string(JSON _low GET "${_lane_after}" range low)
        string(JSON _words_before GET "${_lane_before}" words)
        string(JSON _words_after GET "${_lane_after}" words)
        ps_check("lane 12 is wrong: ${_lane_after}" _name STREQUAL "Left guitar" AND _low EQUAL 24 AND _words_before STREQUAL _words_after)
    else()
        ps_check("lane ${_i} changed too" _lane_before STREQUAL _lane_after)
    endif()
endforeach()

# Maps and key switches, a new lane, a removed lane.
lanes(0 "changed lane 1" set my.json --lane 1 --map 36=24,35=24,36=12:mute)
lanes(0 "lies inside" set my.json --lane 12 --switches "C0:staccato:Short,C2::Palm mute:mute")
lanes(0 "added lane 27" set my.json --lane 27 --name "Voice guide" --words "voice line,vox")
lanes(0 "lanes=26" remove my.json --lane 25)
lanes(0 "27 Voice guide | words: voice line, vox" show my.json)

# Refused changes keep the bytes.
file(SHA256 "${WORK}/my.json" _hash)
lanes(5 "layout.name" set my.json --lane 2 --name Kick)
lanes(5 "layout.option" set my.json --lane 2 --range E5-)
lanes(5 "layout.range" set my.json --lane 2 --range E5-C1)
lanes(5 "there is no lane 25" remove my.json --lane 25)
lanes(2 "needs --name" set my.json --lane 40 --range C1-C2)
lanes(2 "at least one value" set my.json --lane 2)
file(SHA256 "${WORK}/my.json" _hash_after)
ps_check("a refused change wrote the file" _hash STREQUAL _hash_after)

# Wrong names and files.
lanes(5 "shipped: industrial-26" show industrial)
lanes(3 "missing.json" check missing.json)
file(WRITE "${WORK}/broken.json" "{\"schema\":")
lanes(4 "layout.json" check broken.json)
lanes(2 "unknown lanes subcommand" rename my.json)
message("lanes_layouts: OK")
