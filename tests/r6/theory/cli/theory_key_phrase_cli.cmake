# MG-2696 cli.studio_theory_key_phrase (cmake -P, offline): `studio theory key --bars RANGE | --sections`.
#  - without the options the result has neither field; with them every other field stays the same;
#  - a wrong range and wrong combinations are refused with exit 2 and studio.usage.bars.
# Inputs: -DWS=<midigenesis_ws> -DSONG=<song.mgl with sections>
cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/theory_cli_common.cmake")

# result_of(<out var> args...): the result of a good call.
function(result_of out_var)
    run_studio(_out _rc theory key --input "${SONG}" ${ARGN} --json)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "theory key ${ARGN}: exit ${_rc}: ${_out}")
    endif()
    string(JSON _r GET "${_out}" result)
    set(${out_var} "${_r}" PARENT_SCOPE)
endfunction()

result_of(_plain)
foreach(_field phrase sections)
    string(JSON _none ERROR_VARIABLE _missing GET "${_plain}" ${_field})
    if(NOT _missing)
        fail("the plain result carries ${_field}")
    endif()
endforeach()

# only_added(<result> <field>): without the field the result equals the plain one.
macro(only_added result field)
    string(JSON _rest REMOVE "${result}" ${field})
    string(JSON _same EQUAL "${_rest}" "${_plain}")
    if(NOT _same)
        fail("${field}: another field changed")
    endif()
endmacro()

result_of(_phrase --bars 1-2)
only_added("${_phrase}" phrase)
string(JSON _schema GET "${_phrase}" phrase schema)
string(JSON _last GET "${_phrase}" phrase last_bar)
string(JSON _accuracy GET "${_phrase}" phrase accuracy)
if(NOT "${_schema} ${_last} ${_accuracy}" STREQUAL "mg.key_phrase/1 2 not_measured")
    fail("--bars 1-2: '${_schema} ${_last} ${_accuracy}'")
endif()

result_of(_sections --sections)
only_added("${_sections}" sections)
string(JSON _count LENGTH "${_sections}" sections)
if(NOT _count GREATER 0)
    fail("--sections: no rows")
else()
    string(JSON _text GET "${_sections}" sections 0 text)
    string(JSON _name GET "${_sections}" sections 0 section)
    if(_text STREQUAL "" OR _name STREQUAL "")
        fail("--sections: a row without text or name")
    endif()
endif()

foreach(_range 0 4-2 1-99999 one 1-2-3 -2)
    check_error("--bars ${_range}" 2 studio.usage.bars theory key --input "${SONG}" --bars ${_range} --json)
endforeach()
check_error("--bars with --sections" 2 studio.usage.bars theory key --input "${SONG}" --bars 1 --sections --json)
check_error("--sections with --batch" 2 studio.usage.bars theory key --batch --sections --json)
check_error("the unverified profile" 2 key.unknown_option theory key --input "${SONG}" --bars 1 --profile as --json)

if(_failures GREATER 0)
    message(FATAL_ERROR "studio_theory_key_phrase: ${_failures} failure(s)")
endif()
message(STATUS "studio_theory_key_phrase: OK (${_count} sections)")
