# MG-1264, MG-1270, MG-1233 cli.studio_analyze_reports: the blocks lead_repetition, theme_check and groove_baseline of
# `studio analyze --all --json` through the real executable (cmake -P, offline, 0 USD). The song is an eight-bar plan whose
# lead plays one bar eight times over a four-on-the-floor beat:
#  - lead_repetition: share 0.875, seven copies in a row, one melody.looping finding;
#  - theme_check: the compiled theme is realised, and its tagged figure equals the metric longform.theme_recurrence;
#  - groove_baseline: five descriptors, each with value, shuffled_baseline and reference;
#  - without --all none of the blocks is printed; a second run at the same --clock and --seed gives the same bytes (the revision id
#    of the imported song is made from them).
# Inputs: -DWS= -DWORK=
cmake_minimum_required(VERSION 3.25)

set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(analyze out_var)
    execute_process(COMMAND "${WS}" studio analyze ${ARGN} --input "${WORK}/loop.mgl" --clock 2026-01-01T00:00:00Z --seed 1 --json
                    OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "studio analyze ${ARGN} exit ${_rc}: ${_out}${_err}")
    endif()
    set(${out_var} "${_out}" PARENT_SCOPE)
endfunction()
macro(expect json want what)
    string(JSON _v ERROR_VARIABLE _e GET "${json}" ${ARGN})
    if(NOT _v STREQUAL "${want}")
        fail("${what}: got '${_v}', want '${want}' ${_e}")
    endif()
endmacro()

file(WRITE "${WORK}/loop.mgl" "MGL 1
COMPOSITION \"Loop\"
KEY C_MAJOR
TEMPO 120
METER 4/4
SECTION ONE 4 BARS { TYPE VERSE }
SECTION TWO 4 BARS { TYPE CHORUS }
HARMONY main { C | C | C | C }
THEME LOOP { MOTIF C5 E5 D5 G5; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK DRUMS { ENGINE drums_four_on_floor; ROLE DRUMS }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3 }
TRACK LEAD { ROLE LEAD; REGISTER C4..C6; THEME LOOP }
")
analyze(_all --all)
analyze(_again --all)
if(NOT _all STREQUAL _again)
    fail("a second run differs")
endif()
analyze(_plain)
foreach(_block lead_repetition theme_check groove_baseline)
    string(JSON _type ERROR_VARIABLE _e TYPE "${_plain}" result ${_block})
    if(_e STREQUAL "NOTFOUND")
        fail("${_block} is printed without --all")
    endif()
    expect("${_all}" "mg.${_block}/1" "${_block} schema" result ${_block} schema)
endforeach()

# MG-1264
expect("${_all}" "LEAD" "lead name" result lead_repetition leads 0 name)
expect("${_all}" "8" "lead bars" result lead_repetition leads 0 bars)
expect("${_all}" "7" "bar copies" result lead_repetition leads 0 bar_copies)
expect("${_all}" "0.875" "bar-copy share" result lead_repetition leads 0 bar_copy_share)
expect("${_all}" "7" "copies in a row" result lead_repetition leads 0 max_consecutive_bar_copies)
expect("${_all}" "melody.looping" "looping finding" result lead_repetition findings 0 code)

# MG-1270
expect("${_all}" "LOOP" "main theme" result theme_check main_theme)
string(JSON _realised ERROR_VARIABLE _e GET "${_all}" result theme_check realised_recurrence)
string(JSON _tagged ERROR_VARIABLE _e GET "${_all}" result theme_check tagged_recurrence)
if(NOT _realised EQUAL 1)
    fail("realised recurrence '${_realised}', want 1")
endif()
set(_metric "")
string(JSON _count LENGTH "${_all}" result report metrics)
math(EXPR _last "${_count} - 1")
foreach(_i RANGE ${_last})
    string(JSON _id GET "${_all}" result report metrics ${_i} id)
    if(_id STREQUAL "longform.theme_recurrence")
        string(JSON _metric GET "${_all}" result report metrics ${_i} value)
    endif()
endforeach()
if(_metric STREQUAL "" OR NOT _metric EQUAL _tagged)
    fail("tagged recurrence '${_tagged}' is not the metric value '${_metric}'")
endif()

# MG-1233: an entry with the value only does not pass.
string(JSON _n ERROR_VARIABLE _e LENGTH "${_all}" result groove_baseline descriptors)
if(NOT _n EQUAL 5)
    fail("${_n} groove descriptors, want 5")
else()
    foreach(_i RANGE 4)
        foreach(_field value shuffled_baseline reference)
            string(JSON _t ERROR_VARIABLE _e TYPE "${_all}" result groove_baseline descriptors ${_i} ${_field})
            if(NOT _e STREQUAL "NOTFOUND")
                fail("groove descriptor ${_i} has no ${_field}")
            endif()
        endforeach()
    endforeach()
endif()
expect("${_all}" "groove.kick_bass_alignment" "first descriptor" result groove_baseline descriptors 0 id)
string(JSON _t ERROR_VARIABLE _e TYPE "${_all}" result groove_baseline descriptors 0 shuffled_baseline mean)
if(NOT _t STREQUAL "NUMBER")
    fail("kick and bass have no baseline mean (${_t} ${_e})")
endif()
string(JSON _t ERROR_VARIABLE _e TYPE "${_all}" result groove_baseline descriptors 0 reference_note)
if(NOT _t STREQUAL "STRING")
    fail("a song without a style gives no reason for the missing reference")
endif()

if(_failures GREATER 0)
    message(FATAL_ERROR "studio_analyze_reports: ${_failures} failure(s)")
endif()
message(STATUS "studio_analyze_reports: OK")
