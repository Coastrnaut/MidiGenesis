# MG-667 (R6-005) cli.r6_studio_analyze_seeds: `studio analyze seeds` through the real executables (cmake -P, offline).
#  - determinism: two midigenesis_ws runs and one midigenesis_studio_core run with --clock/--seed print identical bytes
#    equal to the golden; without --clock/--seed (and with --dry-run) the `result` object is identical;
#  - result: metric_count == registry_size, seeds 1..5, spec file name only (no path);
#  - negative cases: usage (2; a missing required parameter or one outside the catalog schema is studio.usage.params,
#    MG-684), I/O (3), validation (5), each with ok false and no statistics;
#  - legacy `midigenesis analyze --all` output equals the goldens captured before this feature.
# Inputs: -DWS= -DCORE= -DLEGACY= -DFIXTURES=<tests/fixtures> -DGOLDEN_DIR=<tests/fixtures/r6_registry_report> -DWORK=
# Optional -DUPDATE=1 rewrites the analyze-seeds golden (never used by the test). The golden holds "<spec-sha256>"
# in place of the spec file's sha256 (line endings of the checkout change it); the real hash is checked separately.
# Chore C48-2: with -DCORE_TESTS=<mg_core_tests> the goldens of a runtime pin set (tests/fixtures/runtime-pins) are used
# on the runtime they were recorded on (velocity_arc, key_distance, spectral_centroid_hz and pc_dispersion go through
# std::sin/cos/pow); -DRECORD_SET=<set folder> records the outputs that differ from the Windows goldens into that set.
cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/../../../fixtures/runtime-pins/runtime_pins.cmake")

set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()

function(run_studio exe out_var rc_var)
    execute_process(COMMAND "${exe}" studio analyze seeds ${ARGN} OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    string(REPLACE "\r\n" "\n" _out "${_out}")
    set(${out_var} "${_out}" PARENT_SCOPE)
    set(${rc_var} "${_rc}" PARENT_SCOPE)
endfunction()

function(read_lf path out_var)
    file(READ "${path}" _t)
    string(REPLACE "\r\n" "\n" _t "${_t}")
    set(${out_var} "${_t}" PARENT_SCOPE)
endfunction()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(_plan "${FIXTURES}/mgl/genres/pop.mgl")
set(_det --spec "${_plan}" --n 5 --clock 2026-01-01T00:00:00Z --seed 1 --json)
mg_runtime_golden("${CORE_TESTS}" tests/fixtures/r6_registry_report/analyze_seeds_pop_n5.json _golden)

# ---- determinism and golden ----
run_studio("${WS}" ws1 rc1 ${_det})
run_studio("${WS}" ws2 rc2 ${_det})
run_studio("${CORE}" core1 rc3 ${_det})
if(NOT rc1 EQUAL 0 OR NOT rc2 EQUAL 0 OR NOT rc3 EQUAL 0)
    fail("deterministic runs exit ${rc1}/${rc2}/${rc3}: ${ws1}")
endif()
if(NOT ws1 STREQUAL ws2)
    fail("two midigenesis_ws runs differ")
endif()
if(NOT ws1 STREQUAL core1)
    fail("midigenesis_ws and midigenesis_studio_core differ")
endif()
# The spec's sha256 depends on the checkout's line endings (core.autocrlf), so the golden carries a placeholder; the
# real value is checked against the file itself.
file(SHA256 "${_plan}" _plan_sha)
string(JSON _got_sha GET "${ws1}" result spec sha256)
if(NOT _got_sha STREQUAL _plan_sha)
    fail("result.spec.sha256 ${_got_sha} is not the sha256 of the spec file ${_plan_sha}")
endif()
string(REPLACE "${_plan_sha}" "<spec-sha256>" ws1_cmp "${ws1}")
if(UPDATE)
    file(WRITE "${_golden}" "${ws1_cmp}")
    message(STATUS "golden written")
endif()
read_lf("${_golden}" golden)
read_lf("${GOLDEN_DIR}/analyze_seeds_pop_n5.json" _windows_golden)
if(NOT ws1_cmp STREQUAL _windows_golden)
    mg_runtime_record("${RECORD_SET}" tests/fixtures/r6_registry_report/analyze_seeds_pop_n5.json "${ws1_cmp}")
endif()
if(NOT ws1_cmp STREQUAL golden)
    file(WRITE "${WORK}/actual_pop_n5.json" "${ws1_cmp}")
    fail("output differs from the golden ${_golden} (actual: ${WORK}/actual_pop_n5.json)")
endif()

# ---- result content ----
string(JSON _ok GET "${ws1}" ok)
string(JSON _mc GET "${ws1}" result metric_count)
string(JSON _rs GET "${ws1}" result registry_size)
string(JSON _ml LENGTH "${ws1}" result metrics)
string(JSON _sl LENGTH "${ws1}" result seeds)
string(JSON _file GET "${ws1}" result spec file)
string(JSON _interp GET "${ws1}" result interpretation)
if(NOT _ok STREQUAL "ON" OR NOT _mc EQUAL _rs OR NOT _ml EQUAL _rs OR NOT _sl EQUAL 5 OR _mc LESS 118)
    fail("result shape: ok=${_ok} metric_count=${_mc} registry_size=${_rs} metrics=${_ml} seeds=${_sl}")
endif()
if(NOT _file STREQUAL "pop.mgl" OR NOT _interp STREQUAL "diagnostic, not quality")
    fail("spec.file '${_file}' interpretation '${_interp}'")
endif()
if(ws1 MATCHES "Users" OR ws1 MATCHES "[A-Za-z]:[/\\]")
    fail("output contains a path")
endif()

# ---- result deterministic without --clock/--seed, and with --dry-run ----
run_studio("${WS}" a rca --spec "${_plan}" --n 5 --json)
run_studio("${WS}" b rcb --spec "${_plan}" --n 5 --json --dry-run)
string(JSON _ra GET "${a}" result)
string(JSON _rb GET "${b}" result)
string(JSON _r1 GET "${ws1}" result)
if(NOT rca EQUAL 0 OR NOT rcb EQUAL 0 OR NOT _ra STREQUAL _rb OR NOT _ra STREQUAL _r1)
    fail("result object not deterministic without --clock/--seed or with --dry-run")
endif()

# ---- negative cases ----
execute_process(COMMAND "${CORE}" studio snapshot --input "${_plan}" --out "${WORK}/song.mid" --json OUTPUT_QUIET ERROR_QUIET RESULT_VARIABLE _snap)
if(NOT _snap EQUAL 0)
    fail("could not realise the .mid fixture (${_snap})")
endif()
# Arguments of a case are separated by "," (a ";" would split the case list itself).
set(_cases
    "2|studio.usage.n|--spec,${_plan},--n,0"
    "2|studio.usage.n|--spec,${_plan},--n,101"
    "2|studio.usage.n|--spec,${_plan},--n,x"
    "2|studio.usage.params|--spec,${_plan}"
    "2|studio.usage.params|--input,${_plan},--n,5"
    "2|studio.usage.params|--spec,${_plan},--n,1000"
    "2|studio.usage.params|--n,5"
    "3|ws.import.read|--spec,${WORK}/missing.mgl,--n,5"
    "2|studio.usage.spec_format|--spec,${WORK}/song.mid,--n,5"
    "5|ws.import.plan|--spec,${FIXTURES}/mgl/invalid/bad_pitch.json,--n,5")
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
        if(NOT rc EQUAL _want OR NOT _eok STREQUAL "OFF" OR NOT _ecode STREQUAL _code OR o MATCHES "\"metrics\"")
            fail("case [${_c}] on ${_exe}: exit ${rc} ok ${_eok} code ${_ecode}")
        endif()
    endforeach()
endforeach()

# ---- legacy analyze --all unchanged ----
foreach(_pair "musicxml/tempo_key_changes.mgproj|legacy_analyze_all_tempo_key_changes.json" "r6_export/planted.mgproj|legacy_analyze_all_planted.json")
    string(REPLACE "|" ";" _p "${_pair}")
    list(GET _p 0 _in)
    list(GET _p 1 _gold)
    execute_process(COMMAND "${LEGACY}" analyze --all "${FIXTURES}/${_in}" OUTPUT_VARIABLE _lo RESULT_VARIABLE _lrc)
    string(REPLACE "\r\n" "\n" _lo "${_lo}")
    read_lf("${GOLDEN_DIR}/${_gold}" _lg)
    if(NOT _lo STREQUAL _lg)
        mg_runtime_record("${RECORD_SET}" tests/fixtures/r6_registry_report/${_gold} "${_lo}")
    endif()
    mg_runtime_golden("${CORE_TESTS}" tests/fixtures/r6_registry_report/${_gold} _gold_path)
    read_lf("${_gold_path}" _lg)
    if(NOT _lrc EQUAL 0 OR NOT _lo STREQUAL _lg)
        fail("legacy analyze --all ${_in} differs from ${_gold} (exit ${_lrc})")
    endif()
endforeach()

if(_failures GREATER 0)
    message(FATAL_ERROR "r6_studio_analyze_seeds: ${_failures} failure(s)")
endif()
message(STATUS "r6_studio_analyze_seeds: OK (metric_count=${_mc}, 2 hosts)")
