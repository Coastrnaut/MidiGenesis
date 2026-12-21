# MG-2700 cli.studio_theory_details (cmake -P, offline): `studio theory check --details [--style NAME]`.
#  - without --details the result has no details and equals the result with --details in every other field;
#  - with it the details view is there, with and without a style;
#  - a note list, a style without details and an unknown style are refused with exit 2.
# Inputs: -DWS=<midigenesis_ws> -DSONG=<song.mgl>
cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/theory_cli_common.cmake")

run_studio(_plain _rc theory check --input "${SONG}" --json)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "theory check: exit ${_rc}: ${_plain}")
endif()
string(JSON _plain_result GET "${_plain}" result)
string(JSON _none ERROR_VARIABLE _missing GET "${_plain_result}" details)
if(NOT _missing)
    fail("the result without --details carries details")
endif()

foreach(_style none power_chords)
    run_studio(_out _rc theory check --input "${SONG}" --details --style ${_style} --json)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "theory check --details --style ${_style}: exit ${_rc}: ${_out}")
    endif()
    string(JSON _result GET "${_out}" result)
    string(JSON _schema ERROR_VARIABLE _e GET "${_result}" details schema)
    string(JSON _shown ERROR_VARIABLE _e GET "${_result}" details style)
    if(NOT _schema STREQUAL "mg.theory.voice_details/1" OR NOT _shown STREQUAL _style)
        fail("--style ${_style}: schema '${_schema}', style '${_shown}'")
    endif()
    string(JSON _npairs ERROR_VARIABLE _e LENGTH "${_result}" details pairs)
    if(NOT _npairs GREATER 0)
        fail("--style ${_style}: no part pairs")
    endif()
    string(JSON _rest REMOVE "${_result}" details)
    string(JSON _same EQUAL "${_rest}" "${_plain_result}")
    if(NOT _same)
        fail("--style ${_style}: --details changed another field")
    endif()
endforeach()

check_error("a style without details" 2 studio.usage.details theory check --input "${SONG}" --style power_chords --json)
check_error("details of a note list" 2 studio.usage.details theory check --notes "${SONG}" --details --json)
check_error("an unknown style" 2 studio.usage.details theory check --input "${SONG}" --details --style metal --json)

if(_failures GREATER 0)
    message(FATAL_ERROR "studio_theory_details: ${_failures} failure(s)")
endif()
message(STATUS "studio_theory_details: OK")
