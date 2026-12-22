# MG-669 (R6-008) cli.r6_studio_screen: `studio screen` through the real executables (cmake -P, offline).
#  - baseline: song.mgl against refs.json (self, transposed +5, unrelated): outcome hit; self and transposed overlap 1,
#    unrelated no match; detector name/version, threshold 0.35 uncalibrated, every label with its provenance; two
#    midigenesis_ws runs and one midigenesis_studio_core run give identical bytes; the result equals the golden;
#  - unrelated alone: outcome clear, label kept; --threshold 0.9: caller_set;
#  - negative cases: usage (2), I/O (3), parse (4), validation (5) with ok false and no report;
#  - no directory in any output; the legacy `midigenesis` executable has no studio screen alias.
# Inputs: -DWS= -DCORE= -DLEGACY= -DFIXTURES=<tests/fixtures/r6_screen> -DWORK=
#  - MG-3348 --alerts: two alerts with both passages, feature, reference set, threshold and stage; the default has none.
# Optional -DUPDATE=1 rewrites the golden (never used by the test). The golden holds "<sha256:NAME>" in place of the input
# hashes (line endings of the checkout change them); the real hashes are checked separately.
cmake_minimum_required(VERSION 3.25)

set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()

function(run_studio exe out_var rc_var)
    execute_process(COMMAND "${exe}" studio screen ${ARGN} OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    string(REPLACE "\r\n" "\n" _out "${_out}")
    set(${out_var} "${_out}" PARENT_SCOPE)
    set(${rc_var} "${_rc}" PARENT_SCOPE)
endfunction()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(_song "${FIXTURES}/song.mgl")
set(_refs "${FIXTURES}/refs.json")
set(_det --clock 2026-01-01T00:00:00Z --seed 1 --json)

# ---- baseline ----
run_studio("${WS}" ws1 rc1 --references "${_refs}" --score "${_song}" ${_det})
run_studio("${WS}" ws2 rc2 --references "${_refs}" --score "${_song}" ${_det})
run_studio("${CORE}" core1 rc3 --references "${_refs}" --score "${_song}" ${_det})
if(NOT rc1 EQUAL 0 OR NOT rc2 EQUAL 0 OR NOT rc3 EQUAL 0)
    fail("baseline runs exit ${rc1}/${rc2}/${rc3}: ${ws1}")
endif()
if(NOT ws1 STREQUAL ws2 OR NOT ws1 STREQUAL core1)
    fail("baseline output differs between runs or hosts")
endif()
string(JSON _outcome ERROR_VARIABLE _e GET "${ws1}" result outcome)
string(JSON _cmd ERROR_VARIABLE _e GET "${ws1}" command)
string(JSON _det_name ERROR_VARIABLE _e GET "${ws1}" result detector name)
string(JSON _det_ver ERROR_VARIABLE _e GET "${ws1}" result detector version)
string(JSON _thr ERROR_VARIABLE _e GET "${ws1}" result threshold value)
string(JSON _thr_status ERROR_VARIABLE _e GET "${ws1}" result threshold status)
if(NOT _outcome STREQUAL "hit" OR NOT _cmd STREQUAL "screen" OR NOT _det_name STREQUAL "near_literal_ngram" OR NOT _det_ver STREQUAL "mg-085/1"
   OR NOT ws1 MATCHES "\"value\": ?0[.]35[^0-9]" OR NOT _thr_status STREQUAL "uncalibrated")
    fail("baseline: outcome '${_outcome}' command '${_cmd}' detector '${_det_name}' '${_det_ver}' threshold '${_thr}' '${_thr_status}'")
endif()
set(_want_labels "self|original" "transposed|approved:r6-screen-fixture" "unrelated|original")
foreach(_i 0 1 2)
    string(JSON _l ERROR_VARIABLE _e GET "${ws1}" result sources ${_i} label)
    string(JSON _p ERROR_VARIABLE _e GET "${ws1}" result sources ${_i} provenance)
    list(GET _want_labels ${_i} _w)
    if(NOT "${_l}|${_p}" STREQUAL _w)
        fail("source ${_i}: '${_l}|${_p}' want '${_w}'")
    endif()
endforeach()
string(JSON _nm ERROR_VARIABLE _e LENGTH "${ws1}" result matches)
string(JSON _m0 ERROR_VARIABLE _e GET "${ws1}" result matches 0 source)
string(JSON _m1 ERROR_VARIABLE _e GET "${ws1}" result matches 1 source)
string(JSON _o0 ERROR_VARIABLE _e GET "${ws1}" result matches 0 overlap)
string(JSON _o1 ERROR_VARIABLE _e GET "${ws1}" result matches 1 overlap)
if(NOT _nm EQUAL 2 OR NOT _m0 STREQUAL "self" OR NOT _m1 STREQUAL "transposed" OR NOT _o0 MATCHES "^1([.]0)?$" OR NOT _o1 MATCHES "^1([.]0)?$")
    fail("matches: ${_nm} [${_m0} ${_o0}] [${_m1} ${_o1}]")
endif()
# Real input hashes, then the golden with placeholders.
string(JSON _r GET "${ws1}" result)
foreach(_pair "refs.json|inputs;references" "song.mgl|sources;0" "transposed.mgl|sources;1" "unrelated.mgl|sources;2")
    string(REPLACE "|" ";" _pp "${_pair}")
    list(GET _pp 0 _name)
    list(SUBLIST _pp 1 -1 _path)
    file(SHA256 "${FIXTURES}/${_name}" _sha)
    string(JSON _gf ERROR_VARIABLE _e GET "${_r}" ${_path} file)
    string(JSON _gs ERROR_VARIABLE _e GET "${_r}" ${_path} sha256)
    if(NOT _gf STREQUAL _name OR NOT _gs STREQUAL _sha)
        fail("identity of ${_name}: ${_gf} ${_gs} want ${_sha}")
    endif()
    string(REPLACE "${_sha}" "<sha256:${_name}>" _r "${_r}")
endforeach()
set(_golden "${FIXTURES}/golden_screen.json")
if(UPDATE)
    file(WRITE "${_golden}" "${_r}\n")
    message(STATUS "golden written")
endif()
file(READ "${_golden}" _g)
string(REPLACE "\r\n" "\n" _g "${_g}")
if(NOT "${_r}\n" STREQUAL _g)
    file(WRITE "${WORK}/actual_screen.json" "${_r}\n")
    fail("result differs from the golden ${_golden} (actual: ${WORK}/actual_screen.json)")
endif()

# ---- MG-3807: the error rates of the detector stand beside the hits, with one denominator for each kind of error ----
string(JSON _rates_version ERROR_VARIABLE _e GET "${ws1}" result error_rates detector version)
string(JSON _no_copy_pairs ERROR_VARIABLE _e GET "${ws1}" result error_rates false_hits of)
string(JSON _copy_pairs ERROR_VARIABLE _e GET "${ws1}" result error_rates misses of)
if(NOT _rates_version STREQUAL "mg-085/1" OR NOT _no_copy_pairs EQUAL 100 OR NOT _copy_pairs EQUAL 160)
    fail("error rates: version '${_rates_version}', pairs without a copy '${_no_copy_pairs}', with a copy '${_copy_pairs}'")
endif()

# ---- clear and caller threshold ----
file(WRITE "${WORK}/unrelated_refs.json" "{\"schema\": \"midigenesis.screen_references/1\", \"sources\": [{\"label\": \"unrelated\", \"provenance\": \"original\", \"file\": \"${FIXTURES}/unrelated.mgl\"}]}")
run_studio("${CORE}" o rc --references "${WORK}/unrelated_refs.json" --score "${_song}" ${_det})
string(JSON _oc ERROR_VARIABLE _e GET "${o}" result outcome)
string(JSON _l ERROR_VARIABLE _e GET "${o}" result sources 0 label)
if(NOT rc EQUAL 0 OR NOT _oc STREQUAL "clear" OR NOT _l STREQUAL "unrelated")
    fail("unrelated alone: exit ${rc} outcome ${_oc} label ${_l}")
endif()
run_studio("${CORE}" o rc --references "${_refs}" --threshold 0.9 --score "${_song}" ${_det})
string(JSON _oc ERROR_VARIABLE _e GET "${o}" result outcome)
string(JSON _tv ERROR_VARIABLE _e GET "${o}" result threshold value)
string(JSON _ts ERROR_VARIABLE _e GET "${o}" result threshold status)
if(NOT rc EQUAL 0 OR NOT _oc STREQUAL "hit" OR NOT o MATCHES "\"value\": ?0[.]9[^0-9]" OR NOT _ts STREQUAL "caller_set")
    fail("threshold 0.9: exit ${rc} outcome ${_oc} value ${_tv} status ${_ts}")
endif()

# ---- MG-3348: --alerts adds one alert per hit with both passages, feature, reference set, threshold and stage ----
run_studio("${WS}" o rc --references "${_refs}" --score "${_song}" --alerts ${_det})
string(JSON _as ERROR_VARIABLE _e GET "${o}" result alerts schema)
string(JSON _an ERROR_VARIABLE _e GET "${o}" result alerts count)
string(JSON _ast ERROR_VARIABLE _e GET "${o}" result alerts stage)
string(JSON _arc ERROR_VARIABLE _e GET "${o}" result alerts reference_set count)
if(NOT rc EQUAL 0 OR NOT _as STREQUAL "mg.screen.alerts/1" OR NOT _an EQUAL 2 OR NOT _ast STREQUAL "studio screen" OR NOT _arc EQUAL 3)
    fail("alerts: exit ${rc} schema '${_as}' count '${_an}' stage '${_ast}' reference set '${_arc}'")
endif()
foreach(_i 0 1)
    string(JSON _src ERROR_VARIABLE _e GET "${o}" result alerts alerts ${_i} source)
    string(JSON _sb ERROR_VARIABLE _e GET "${o}" result alerts alerts ${_i} song_passage bars 0)
    string(JSON _rt ERROR_VARIABLE _e GET "${o}" result alerts alerts ${_i} reference_passage track)
    string(JSON _rb ERROR_VARIABLE _e GET "${o}" result alerts alerts ${_i} reference_passage bars 1)
    string(JSON _f0 ERROR_VARIABLE _e GET "${o}" result alerts alerts ${_i} features 0 name)
    string(JSON _tst ERROR_VARIABLE _e GET "${o}" result alerts alerts ${_i} threshold status)
    string(JSON _txt ERROR_VARIABLE _e GET "${o}" result alerts alerts ${_i} text)
    if(NOT _sb EQUAL 1 OR _rt STREQUAL "" OR NOT _rb GREATER 0 OR NOT _f0 STREQUAL "top-line 6-note sequence overlap" OR NOT _tst STREQUAL "uncalibrated"
       OR NOT _txt MATCHES "reference set: 3 source[(]s[)]" OR NOT _txt MATCHES "threshold 0[.]35 [(]uncalibrated[)]; stage studio screen$")
        fail("alert ${_i} (${_src}): bars '${_sb}' reference '${_rt}' '${_rb}' feature '${_f0}' threshold '${_tst}' text '${_txt}'")
    endif()
endforeach()
string(JSON _no_alerts ERROR_VARIABLE _e GET "${ws1}" result alerts)
if(_e STREQUAL "NOTFOUND")
    fail("the default output carries alerts")
endif()

# ---- negative cases ----
file(WRITE "${WORK}/notjson.json" "{ nope")
file(WRITE "${WORK}/wrongschema.json" "{\"schema\": \"other\", \"sources\": []}")
file(WRITE "${WORK}/empty.json" "{\"schema\": \"midigenesis.screen_references/1\", \"sources\": []}")
file(WRITE "${WORK}/missingfile.json" "{\"schema\": \"midigenesis.screen_references/1\", \"sources\": [{\"label\": \"x\", \"provenance\": \"original\", \"file\": \"gone.mgl\"}]}")
file(WRITE "${WORK}/scraped.json" "{\"schema\": \"midigenesis.screen_references/1\", \"sources\": [{\"label\": \"x\", \"provenance\": \"scraped\", \"file\": \"${FIXTURES}/song.mgl\"}]}")
file(WRITE "${WORK}/dup.json" "{\"schema\": \"midigenesis.screen_references/1\", \"sources\": [{\"label\": \"x\", \"provenance\": \"original\", \"file\": \"${FIXTURES}/song.mgl\"}, {\"label\": \"x\", \"provenance\": \"original\", \"file\": \"${FIXTURES}/song.mgl\"}]}")
file(WRITE "${WORK}/nolabel.json" "{\"schema\": \"midigenesis.screen_references/1\", \"sources\": [{\"label\": \"\", \"provenance\": \"original\", \"file\": \"${FIXTURES}/song.mgl\"}]}")
set(_cases
    "2|studio.usage.params|--score,${_song}"
    "2|studio.usage.threshold|--references,${_refs},--threshold,1.5,--score,${_song}"
    "2|studio.usage.threshold|--references,${_refs},--threshold,0,--score,${_song}"
    "2|studio.usage.references|--references,${WORK}/empty.json,--score,${_song}"
    "3|studio.io.references|--references,${WORK}/missing.json,--score,${_song}"
    "3|studio.io.reference|--references,${WORK}/missingfile.json,--score,${_song}"
    "4|studio.parse.references|--references,${WORK}/notjson.json,--score,${_song}"
    "4|studio.parse.references|--references,${WORK}/wrongschema.json,--score,${_song}"
    "5|studio.validation.source|--references,${WORK}/scraped.json,--score,${_song}"
    "5|studio.validation.source|--references,${WORK}/dup.json,--score,${_song}"
    "5|studio.validation.source|--references,${WORK}/nolabel.json,--score,${_song}")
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
        if(NOT rc EQUAL _want OR NOT _eok STREQUAL "OFF" OR NOT _ecode STREQUAL _code OR o MATCHES "near_literal_ngram")
            fail("case [${_c}] on ${_exe}: exit ${rc} ok ${_eok} code ${_ecode}")
        endif()
    endforeach()
endforeach()

# ---- privacy and no legacy alias ----
if(ws1 MATCHES "Users" OR ws1 MATCHES "[A-Za-z]:[/\\]" OR ws1 MATCHES "fixtures/")
    fail("output contains a path")
endif()
execute_process(COMMAND "${LEGACY}" studio screen --references "${_refs}" --score "${_song}" --json OUTPUT_VARIABLE _lo ERROR_VARIABLE _le RESULT_VARIABLE _lrc)
if(_lrc EQUAL 0 OR _lo MATCHES "near_literal_ngram")
    fail("the legacy midigenesis executable answered studio screen (exit ${_lrc})")
endif()

if(_failures GREATER 0)
    message(FATAL_ERROR "r6_studio_screen: ${_failures} failure(s)")
endif()
message(STATUS "r6_studio_screen: OK (golden report, 2 hosts)")
