# MG-1445 cli.adherence.unmeasured_listed: the adherence report lists every brief ask with status met, not_met or
# unmeasured; an ask with no metric ("dreamy", free-text asks) or a label declared but not measured (MGL GENRE, a second
# TEMPO) is listed as unmeasured and never counted as met. cmake -DCLI=<midigenesis> -DWORK=<dir> -P
# adherence_unmeasured.cmake (offline; the song is generated here).
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()

execute_process(COMMAND "${CLI}" generate --preset pop --tempo 90 --key C:major --seed 3 --out "${WORK}/song.mid"
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _o ERROR_VARIABLE _e)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "generate failed (${_rc}): ${_e}")
endif()

# Checks the asks part of one report: every expected "ask|status|requested-substring" row is there, the totals match
# the rows, and no unmeasured row is counted as met.
function(check_report label json expected)
    string(JSON _asks ERROR_VARIABLE _err GET "${json}" asks)
    if(_err)
        fail("${label}: no asks part: ${_err}")
        set(_failures ${_failures} PARENT_SCOPE)
        return()
    endif()
    string(JSON _n LENGTH "${_asks}" items)
    set(_met 0)
    set(_not 0)
    set(_unm 0)
    set(_rows "")
    if(_n GREATER 0)
        math(EXPR _last "${_n} - 1")
        foreach(_i RANGE ${_last})
            string(JSON _a GET "${_asks}" items ${_i} ask)
            string(JSON _s GET "${_asks}" items ${_i} status)
            string(JSON _r GET "${_asks}" items ${_i} requested)
            if(_s STREQUAL "met")
                math(EXPR _met "${_met} + 1")
            elseif(_s STREQUAL "not_met")
                math(EXPR _not "${_not} + 1")
            elseif(_s STREQUAL "unmeasured")
                math(EXPR _unm "${_unm} + 1")
                string(JSON _why ERROR_VARIABLE _we GET "${_asks}" items ${_i} reason)
                if(_we OR _why STREQUAL "")
                    fail("${label}: unmeasured row ${_a} has no reason")
                endif()
            else()
                fail("${label}: row ${_a} has status '${_s}'")
            endif()
            list(APPEND _rows "${_a}|${_s}|${_r}")
        endforeach()
    endif()
    foreach(_k met not_met unmeasured total)
        string(JSON _v_${_k} GET "${_asks}" ${_k})
    endforeach()
    math(EXPR _sum "${_met} + ${_not} + ${_unm}")
    if(NOT _v_met EQUAL _met OR NOT _v_not_met EQUAL _not OR NOT _v_unmeasured EQUAL _unm OR NOT _v_total EQUAL _sum
       OR NOT _v_total EQUAL _n)
        fail("${label}: totals met=${_v_met}/${_met} not_met=${_v_not_met}/${_not} unmeasured=${_v_unmeasured}/${_unm} total=${_v_total}/${_n}")
    endif()
    foreach(_e IN LISTS expected)
        string(REPLACE "|" ";" _parts "${_e}")
        list(GET _parts 0 _ea)
        list(GET _parts 1 _es)
        list(GET _parts 2 _er)
        set(_found FALSE)
        foreach(_row IN LISTS _rows)
            string(REPLACE "|" ";" _rp "${_row}")
            list(GET _rp 0 _ra)
            list(GET _rp 1 _rs)
            list(GET _rp 2 _rr)
            string(FIND "${_rr}" "${_er}" _pos)
            if(_ra STREQUAL _ea AND _rs STREQUAL _es AND _pos GREATER -1)
                set(_found TRUE)
            endif()
        endforeach()
        if(NOT _found)
            fail("${label}: expected row ${_e} not in [${_rows}]")
        endif()
    endforeach()
    set(_failures ${_failures} PARENT_SCOPE)
endfunction()

# 1. A prompt with a mood word: tempo measured, "dreamy" unmeasured.
execute_process(COMMAND "${CLI}" adherence "${WORK}/song.mid" --prompt "a dreamy ambient piece in C major at 90 bpm"
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _rc EQUAL 0)
    fail("prompt: rc ${_rc}: ${_err}")
else()
    check_report("prompt" "${_out}" "tempo|met|90;mood|unmeasured|dreamy")
endif()

# 2. A JSON brief: free-text asks and the findings-only fields are unmeasured; tempo is measured.
file(WRITE "${WORK}/brief.json" [=[{"schema": "midigenesis.brief/1", "tempo": 90, "asks": ["warm low strings", "sounds like rain", "warm low strings"],
 "role_ranges": [{"role": "bass", "low": 28, "high": 55}], "chromaticism": "passing"}]=])
execute_process(COMMAND "${CLI}" adherence "${WORK}/song.mid" --brief "${WORK}/brief.json"
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _rc EQUAL 0)
    fail("brief: rc ${_rc}: ${_err}")
else()
    check_report("brief" "${_out}" "tempo|met|90;ask|unmeasured|warm low strings;ask|unmeasured|sounds like rain;role_ranges|unmeasured|28..55;chromaticism|unmeasured|passing")
    string(JSON _u GET "${_out}" asks unmeasured)
    if(NOT _u EQUAL 5)
        fail("brief: unmeasured ${_u}, expected 5 (the repeated ask is listed twice)")
    endif()
    string(JSON _m GET "${_out}" asks met)
    if(NOT _m EQUAL 1)
        fail("brief: met ${_m}, expected 1 (tempo only)")
    endif()
endif()

# 3. A brief with only free-text asks still gives a report with met 0.
file(WRITE "${WORK}/only.json" [=[{"asks": ["dreamy"]}]=])
execute_process(COMMAND "${CLI}" adherence "${WORK}/song.mid" --brief "${WORK}/only.json"
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _rc EQUAL 0)
    fail("only asks: rc ${_rc}: ${_err}")
else()
    check_report("only asks" "${_out}" "ask|unmeasured|dreamy")
    string(JSON _m GET "${_out}" asks met)
    if(NOT _m EQUAL 0)
        fail("only asks: met ${_m}")
    endif()
endif()

# 4. An MGL brief: GENRE, SCALE and the second TEMPO and METER are declared but not measured.
file(WRITE "${WORK}/plan.mgl" [=[MGL 1
COMPOSITION "Asks"
GENRE pop
KEY C_MAJOR
SCALE DORIAN
TEMPO 90
TEMPO 100 AT BAR 5
METER 4/4
METER 3/4 AT BAR 5
SECTION intro 4 BARS
SECTION main 4 BARS
]=])
execute_process(COMMAND "${CLI}" adherence "${WORK}/song.mid" --brief "${WORK}/plan.mgl"
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _rc EQUAL 0)
    fail("mgl: rc ${_rc}: ${_err}")
else()
    check_report("mgl" "${_out}" "tempo|met|90;genre|unmeasured|pop;tempo|unmeasured|100 bpm;scale|unmeasured|dorian;meter|unmeasured|3/4 at bar 5")
endif()

# 5. Bad asks are refused (a wrong type exit 4, a bad value exit 5), never dropped.
foreach(_bad [=[{"asks": "dreamy"}]=] [=[{"asks": []}]=] [=[{"asks": ["  "]}]=] [=[{"asks": [3]}]=])
    file(WRITE "${WORK}/bad.json" "${_bad}")
    execute_process(COMMAND "${CLI}" adherence "${WORK}/song.mid" --brief "${WORK}/bad.json"
                    RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
    if(NOT (_rc EQUAL 4 AND _err MATCHES "adherence\\.brief\\.type") AND NOT (_rc EQUAL 5 AND _err MATCHES "adherence\\.brief\\.value"))
        fail("bad asks ${_bad}: rc ${_rc} ${_err}")
    endif()
endforeach()

if(_failures GREATER 0)
    message(FATAL_ERROR "adherence_unmeasured: ${_failures} failure(s)")
endif()
message(STATUS "adherence_unmeasured: OK")
