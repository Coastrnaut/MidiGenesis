# MG-668 (R6-007) cli.r6_studio_adherence: `studio adherence` through the real executables (cmake -P, offline).
#  - baseline: frozen R6-004 brief sidecar main-01, plan main-01.mgl, song realised from it: outcome pass; two
#    midigenesis_ws runs and one midigenesis_studio_core run give identical bytes; the result equals the golden;
#  - planted cases (files written in WORK from the fixture text): plan TEMPO 132, song TEMPO 132, a plan with one more
#    section of the same total length and chords, a song whose harmony is a whole tone up (declared KEY unchanged): each fails on
#    its own fields, compared with goldens;
#  - negative cases: usage (2), I/O (3), parse (4), validation (5) with ok false and no report;
#  - no directory in any output; the legacy `midigenesis` executable has no studio adherence alias.
# Inputs: -DWS= -DCORE= -DLEGACY= -DFIXTURES=<tests/fixtures> -DGOLDEN_DIR=<tests/fixtures/r6_adherence> -DWORK=
# Optional -DUPDATE=1 rewrites the goldens (never used by the test). Goldens hold "<plan-sha256>"/"<brief-sha256>" in
# place of the input hashes (line endings of the checkout change them); the real hashes are checked separately.
cmake_minimum_required(VERSION 3.25)

set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
    # Also counted globally: a fail() called inside a function only changes that function's _failures.
    set_property(GLOBAL APPEND PROPERTY test_fail_log "+")
endmacro()

function(run_studio exe out_var rc_var)
    execute_process(COMMAND "${exe}" studio adherence ${ARGN} OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    string(REPLACE "\r\n" "\n" _out "${_out}")
    set(${out_var} "${_out}" PARENT_SCOPE)
    set(${rc_var} "${_rc}" PARENT_SCOPE)
endfunction()

function(read_lf path out_var)
    file(READ "${path}" _t)
    string(REPLACE "\r\n" "\n" _t "${_t}")
    set(${out_var} "${_t}" PARENT_SCOPE)
endfunction()

# Result object with the input hashes replaced by placeholders.
function(result_of env plan brief out_var)
    string(JSON _r GET "${env}" result)
    file(SHA256 "${plan}" _ps)
    string(REPLACE "${_ps}" "<plan-sha256>" _r "${_r}")
    if(brief)
        file(SHA256 "${brief}" _bs)
        string(REPLACE "${_bs}" "<brief-sha256>" _r "${_r}")
    endif()
    set(${out_var} "${_r}\n" PARENT_SCOPE)
endfunction()

function(check_golden name text)
    set(_g "${GOLDEN_DIR}/${name}.json")
    if(UPDATE)
        file(WRITE "${_g}" "${text}")
        message(STATUS "golden ${name} written")
    endif()
    read_lf("${_g}" _golden)
    if(NOT text STREQUAL _golden)
        file(WRITE "${WORK}/actual_${name}.json" "${text}")
        fail("${name}: result differs from the golden ${_g} (actual: ${WORK}/actual_${name}.json)")
    endif()
endfunction()

function(failed_fields env out_var)
    string(JSON _n LENGTH "${env}" result failed_fields)
    set(_l "")
    if(_n GREATER 0)
        math(EXPR _last "${_n} - 1")
        foreach(_i RANGE ${_last})
            string(JSON _f GET "${env}" result failed_fields ${_i})
            list(APPEND _l "${_f}")
        endforeach()
    endif()
    set(${out_var} "${_l}" PARENT_SCOPE)
endfunction()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(_brief "${FIXTURES}/r6/main/sidecars/main-01.targets.json")
set(_plan "${FIXTURES}/r6/main/songs/main-01.mgl")
set(_det --clock 2026-01-01T00:00:00Z --seed 1 --json)

# ---- baseline: determinism across runs and hosts, golden ----
run_studio("${WS}" ws1 rc1 --brief "${_brief}" --plan "${_plan}" --score "${_plan}" ${_det})
run_studio("${WS}" ws2 rc2 --brief "${_brief}" --plan "${_plan}" --score "${_plan}" ${_det})
run_studio("${CORE}" core1 rc3 --brief "${_brief}" --plan "${_plan}" --score "${_plan}" ${_det})
if(NOT rc1 EQUAL 0 OR NOT rc2 EQUAL 0 OR NOT rc3 EQUAL 0)
    fail("baseline runs exit ${rc1}/${rc2}/${rc3}: ${ws1}")
endif()
if(NOT ws1 STREQUAL ws2 OR NOT ws1 STREQUAL core1)
    fail("baseline output differs between runs or hosts")
endif()
string(JSON _outcome GET "${ws1}" result outcome)
string(JSON _cmd GET "${ws1}" command)
string(JSON _schema GET "${ws1}" schema)
if(NOT _outcome STREQUAL "pass" OR NOT _cmd STREQUAL "adherence" OR NOT _schema STREQUAL "mg.studio.cli/1")
    fail("baseline: outcome '${_outcome}' command '${_cmd}' schema '${_schema}'")
endif()
file(SHA256 "${_plan}" _plan_sha)
string(JSON _got_sha GET "${ws1}" result inputs plan sha256)
string(JSON _got_file GET "${ws1}" result inputs plan file)
if(NOT _got_sha STREQUAL _plan_sha OR NOT _got_file STREQUAL "main-01.mgl")
    fail("inputs.plan ${_got_file} ${_got_sha} is not main-01.mgl ${_plan_sha}")
endif()
string(JSON _rk GET "${ws1}" result realised_key evidence)
string(JSON _sl GET "${ws1}" result shipped label)
if(NOT _rk STREQUAL "notes_only" OR NOT _sl STREQUAL "shipped")
    fail("key evidence labels: realised '${_rk}' shipped '${_sl}'")
endif()
result_of("${ws1}" "${_plan}" "${_brief}" _r)
check_golden(baseline "${_r}")

# ---- planted files ----
file(READ "${_plan}" _text)
string(REPLACE "TEMPO 124" "TEMPO 132" _t132 "${_text}")
file(WRITE "${WORK}/tempo132.mgl" "${_t132}")
# VERSE_2 split into two 4-bar sections: same length and, with the 4-bar harmony cycle, the same chords.
string(REPLACE "SECTION VERSE_2 8 BARS { TYPE VERSE; ENERGY 0.5 }"
               "SECTION VERSE_2 4 BARS { TYPE VERSE; ENERGY 0.5 }\nSECTION VERSE_2B 4 BARS { TYPE VERSE; ENERGY 0.5 }" _t7 "${_text}")
file(WRITE "${WORK}/sections7.mgl" "${_t7}")
string(REPLACE "HARMONY main { C | G | Am | F }" "HARMONY main { D | A | Bm | G }" _tD "${_text}")
file(WRITE "${WORK}/harmony_up.mgl" "${_tD}")
if(_t132 STREQUAL _text OR _t7 STREQUAL _text OR _tD STREQUAL _text)
    fail("a planted replacement did not apply (fixture text changed?)")
endif()

# case name | plan | song | expected failed fields (comma separated, sorted)
set(_cases
    "plan_tempo|${WORK}/tempo132.mgl|${_plan}|plan_vs_brief.tempo,score_vs_plan.tempo"
    "song_tempo|${_plan}|${WORK}/tempo132.mgl|score_vs_plan.tempo"
    "plan_sections|${WORK}/sections7.mgl|${_plan}|plan_vs_brief.sections,score_vs_plan.sections"
    "song_key|${_plan}|${WORK}/harmony_up.mgl|score_vs_plan.chords,score_vs_plan.key")
foreach(_c IN LISTS _cases)
    string(REPLACE "|" ";" _p "${_c}")
    list(GET _p 0 _name)
    list(GET _p 1 _cplan)
    list(GET _p 2 _csong)
    list(GET _p 3 _want)
    string(REPLACE "," ";" _want "${_want}")
    run_studio("${CORE}" o rc --brief "${_brief}" --plan "${_cplan}" --score "${_csong}" ${_det})
    if(NOT rc EQUAL 0)
        fail("${_name}: exit ${rc}: ${o}")
        continue()
    endif()
    string(JSON _oc GET "${o}" result outcome)
    failed_fields("${o}" _got)
    if(NOT _oc STREQUAL "fail" OR NOT "${_got}" STREQUAL "${_want}")
        fail("${_name}: outcome ${_oc} failed [${_got}] want [${_want}]")
    endif()
    result_of("${o}" "${_cplan}" "${_brief}" _r)
    check_golden("${_name}" "${_r}")
endforeach()
# The harmony-shifted song still declares the plan key: the key verdict comes from the notes, not the declaration.
run_studio("${CORE}" o rc --plan "${_plan}" --score "${WORK}/harmony_up.mgl" ${_det})
string(JSON _dk GET "${o}" result declared_key)
string(JSON _km GET "${o}" result score_vs_plan key margin)
if(NOT _dk STREQUAL "C major" OR _km EQUAL 0)
    fail("harmony_up: declared key '${_dk}' key margin '${_km}'")
endif()

# ---- negative cases ----
file(WRITE "${WORK}/bad_plan.mgl" "MGL 1\nTEMPO fast\n")
set(_cases
    "2|studio.usage.params|--score,${_plan}"
    "2|studio.usage.song|--plan,${_plan},--score,${_plan},--input,${_plan}"
    "3|studio.io.plan|--plan,${WORK}/missing.mgl,--score,${_plan}"
    "3|studio.io.brief|--plan,${_plan},--brief,${WORK}/missing.json,--score,${_plan}"
    "4|studio.parse.brief|--plan,${_plan},--brief,${_plan},--score,${_plan}"
    "5|studio.validation.plan|--plan,${WORK}/bad_plan.mgl,--score,${_plan}")
foreach(_c IN LISTS _cases)
    string(REPLACE "|" ";" _parts "${_c}")
    string(REPLACE "," ";" _parts "${_parts}")
    list(GET _parts 0 _want)
    list(GET _parts 1 _code)
    list(SUBLIST _parts 2 -1 _args)
    foreach(_exe "${WS}" "${CORE}")
        run_studio("${_exe}" o rc ${_args} --json)
        string(JSON _eok ERROR_VARIABLE _jerr GET "${o}" ok)
        string(JSON _ecode ERROR_VARIABLE _jerr2 GET "${o}" error code)
        if(NOT rc EQUAL _want OR NOT _eok STREQUAL "OFF" OR NOT _ecode STREQUAL _code OR o MATCHES "score_vs_plan")
            fail("case [${_c}] on ${_exe}: exit ${rc} ok ${_eok} code ${_ecode}")
        endif()
    endforeach()
endforeach()

# ---- privacy and no legacy alias ----
if(ws1 MATCHES "Users" OR ws1 MATCHES "[A-Za-z]:[/\\]" OR ws1 MATCHES "fixtures/")
    fail("output contains a path")
endif()
execute_process(COMMAND "${LEGACY}" studio adherence --plan "${_plan}" --score "${_plan}" --json OUTPUT_VARIABLE _lo ERROR_VARIABLE _le RESULT_VARIABLE _lrc)
if(_lrc EQUAL 0 OR _lo MATCHES "score_vs_plan")
    fail("the legacy midigenesis executable answered studio adherence (exit ${_lrc})")
endif()

get_property(_fail_log GLOBAL PROPERTY test_fail_log)
list(LENGTH _fail_log _fail_count)
if(_fail_count GREATER _failures)
    set(_failures ${_fail_count})
endif()
if(_failures GREATER 0)
    message(FATAL_ERROR "r6_studio_adherence: ${_failures} failure(s)")
endif()
message(STATUS "r6_studio_adherence: OK (5 golden reports, 2 hosts)")
