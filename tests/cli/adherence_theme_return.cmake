# MG-2376 cli.adherence.theme_return: a brief's `theme_return` through `midigenesis adherence`: the theme of section A comes
# back in the coda on another instrument (met), another tune there is not met, and a label that is unknown, the section
# itself or a later one is refused with exit 5.
#   cmake -DCLI=<midigenesis> -DWORK=<dir> -P adherence_theme_return.cmake      Offline; the songs are written here.
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()

# song(<name> <theme of the coda>): PIANO plays TUNE in A, ORGAN plays OTHER in B, STRINGS play the given theme in the coda.
function(song name coda_theme)
    file(WRITE "${WORK}/${name}.mgl" "MGL 1
COMPOSITION \"Theme return\"
KEY C_MAJOR
TEMPO 100
METER 4/4
SECTION A 2 BARS { TYPE VERSE; HARMONY main }
SECTION B 2 BARS { TYPE BRIDGE; HARMONY main }
SECTION CODA 2 BARS { TYPE OUTRO; HARMONY main }
HARMONY main { C | G }
THEME TUNE { MOTIF C4 D4 E4 G4; RHYTHM 1/8 1/8 1/4 1/2 }
THEME OTHER { MOTIF A4 F4; RHYTHM 1/2 1/2 }
TRACK PIANO { ROLE LEAD; CHANNEL 1; THEME TUNE; SECTIONS A }
TRACK ORGAN { ROLE PAD; CHANNEL 2; THEME OTHER; SECTIONS B }
TRACK STRINGS { ROLE STRINGS; CHANNEL 3; THEME ${coda_theme}; SECTIONS CODA }
")
    execute_process(COMMAND "${CLI}" mgl compile "${WORK}/${name}.mgl" --out "${WORK}/${name}.mid" --project "${WORK}/${name}.mgproj"
                    RESULT_VARIABLE _rc OUTPUT_VARIABLE _o ERROR_VARIABLE _e)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "mgl compile ${name} failed (${_rc}): ${_o}${_e}")
    endif()
endfunction()
song(back TUNE)
song(gone OTHER)

# ask(<prefix> <song> <index of the section that asks, 0 to 2> <label>): <prefix>_RC, <prefix>_OUT, <prefix>_ERR
macro(ask prefix name index label)
    set(_s0 "{\"label\":\"A\"}")
    set(_s1 "{\"label\":\"B\"}")
    set(_s2 "{\"label\":\"CODA\"}")
    string(REPLACE "}" ",\"theme_return\":\"${label}\"}" _s${index} "${_s${index}}")
    file(WRITE "${WORK}/brief.json" "{\"schema\":\"midigenesis.brief/1\",\"sections\":[${_s0},${_s1},${_s2}]}")
    execute_process(COMMAND "${CLI}" adherence "${WORK}/${name}.mgproj" --brief "${WORK}/brief.json"
                    RESULT_VARIABLE ${prefix}_RC OUTPUT_VARIABLE ${prefix}_OUT ERROR_VARIABLE ${prefix}_ERR)
endmacro()

# item(<json> <met> <actual>): the one section.theme_return item of the report
function(item json met actual)
    set(${met} "" PARENT_SCOPE)
    set(${actual} "no item" PARENT_SCOPE)
    string(JSON _n ERROR_VARIABLE _err LENGTH "${json}" structure items)
    if(_err OR _n EQUAL 0)
        return()
    endif()
    math(EXPR _last "${_n} - 1")
    foreach(_i RANGE ${_last})
        string(JSON _c GET "${json}" structure items ${_i} constraint)
        if(_c STREQUAL "section.theme_return")
            string(JSON _m GET "${json}" structure items ${_i} satisfied)
            string(JSON _a GET "${json}" structure items ${_i} actual)
            set(${met} "${_m}" PARENT_SCOPE)
            set(${actual} "${_a}" PARENT_SCOPE)
        endif()
    endforeach()
endfunction()

ask(BACK back 2 A)
item("${BACK_OUT}" _met _actual)
if(NOT BACK_RC EQUAL 0 OR NOT _met STREQUAL "ON" OR NOT _actual MATCHES "^returns on STRINGS [(]from PIANO[)], similarity 1[.]0000, exact$")
    fail("theme back on the strings: exit ${BACK_RC}, met '${_met}', '${_actual}' ${BACK_ERR}")
endif()
ask(GONE gone 2 A)
item("${GONE_OUT}" _met _actual)
if(NOT GONE_RC EQUAL 0 OR NOT _met STREQUAL "OFF" OR NOT _actual MATCHES "^absent [(]best STRINGS/PIANO ")
    fail("another tune in the coda: exit ${GONE_RC}, met '${_met}', '${_actual}' ${GONE_ERR}")
endif()
foreach(_case "2|NOWHERE|section 3" "1|B|section 2" "0|CODA|section 1")
    string(REPLACE "|" ";" _p "${_case}")
    list(GET _p 0 _index)
    list(GET _p 1 _label)
    list(GET _p 2 _where)
    ask(BAD back ${_index} ${_label})
    if(NOT BAD_RC EQUAL 5 OR NOT BAD_OUT STREQUAL "" OR NOT BAD_ERR MATCHES "${_where} theme_return '${_label}' must name an earlier section")
        fail("${_where} asks for ${_label}: exit ${BAD_RC} ${BAD_ERR}")
    endif()
endforeach()

if(_failures GREATER 0)
    message(FATAL_ERROR "adherence_theme_return: ${_failures} failure(s)")
endif()
message(STATUS "adherence_theme_return: OK")
