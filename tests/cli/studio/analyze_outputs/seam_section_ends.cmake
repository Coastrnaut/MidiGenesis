cmake_minimum_required(VERSION 3.25)
# MG-3083 cli.seam_table_section_ends: `studio lab seam-table` shows the bar and the cadence of each section end.
# Every note of section_ends.mgl is written out, so the expected rows follow from the notes:
#   A ends G to C, both in root position, with C on top: PAC. B starts at bar 5.
#   B ends C to A minor: no cadence, "undefined" at bar 9 (the study field "subtype" keeps its "none").
#   C is silent: nothing to read, "undefined" at bar 13 (the study field "subtype" stays null).
# Inputs: CORE (midigenesis_studio_core), PLAN.
execute_process(COMMAND "${CORE}" studio lab seam-table --input "${PLAN}" --seeds 1 --mode default --json
                OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "seam-table failed (${rc}): ${err}")
endif()
string(JSON count LENGTH "${out}" result records 0 boundaries)
if(NOT count EQUAL 3)
    message(FATAL_ERROR "${count} section ends, expected 3")
endif()

function(section_end index bar cadence subtype)
    string(JSON row GET "${out}" result records 0 boundaries ${index})
    string(JSON got_bar ERROR_VARIABLE e1 GET "${row}" bar)
    string(JSON got_cadence ERROR_VARIABLE e2 GET "${row}" cadence)
    string(JSON got_type TYPE "${row}" subtype)
    set(got_subtype "null")
    if(NOT got_type STREQUAL "NULL")
        string(JSON got_subtype GET "${row}" subtype)
    endif()
    if(NOT "${got_bar} ${got_cadence} ${got_subtype}" STREQUAL "${bar} ${cadence} ${subtype}")
        message(FATAL_ERROR "section end ${index}: bar ${got_bar}, cadence ${got_cadence}, subtype ${got_subtype}; "
                            "expected bar ${bar}, cadence ${cadence}, subtype ${subtype}")
    endif()
endfunction()

section_end(0 5 PAC PAC)
section_end(1 9 undefined none)
section_end(2 13 undefined null)
message(STATUS "seam section ends: OK")
