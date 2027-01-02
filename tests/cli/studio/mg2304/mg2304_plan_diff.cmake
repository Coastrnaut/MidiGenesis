# MG-2304 backlog.r8_031.ac01: `studio plan diff --melody-metrics` through the real executable (cmake -P, offline).
#  - steps.mgl imported with seed 7, diffed with seed 7: every melody row's delta is 0 (null only where both sides are
#    unknown), the block names seed 7; diffed with seed 1 at least one delta is not 0 (the case depends on the seed, PF-1);
#  - leaps.mgl with seed 7: melody.stepwise_ratio after < before;
#  - the rows are exactly the registry's melody-category metrics in registry order (the fixed list below, copied from
#    docs/metrics/metric-registry.json; a registry change that alters it fails here on purpose, PF-2);
#  - without the flag the result has no melody_metrics and equals the flagged result with that block removed;
#  - without the flag the diff of leaps.mgl equals golden_plan_diff.json, recorded with a build from before the flag (c3c9a59fe9);
#    two fields of later features were added by hand: engine_swap_count (MG-4278) and "Song settings changed" in the summary (MG-4161).
#    from_hash and to_hash are the hashes of the whole stored song, so they only have to be SHA-256 values; music_hash is compared.
# Inputs: -DWS=<midigenesis_ws> -DFIXTURES=<tests/fixtures/mg2304> -DWORK=<dir> [-DUPDATE=1: write the golden again]
cmake_minimum_required(VERSION 3.25)
foreach(_v WS FIXTURES WORK)
    if(NOT ${_v})
        message(FATAL_ERROR "mg2304_plan_diff: pass -D${_v}=...")
    endif()
endforeach()
set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()
macro(run out)
    execute_process(COMMAND "${WS}" ${ARGN} --json WORKING_DIRECTORY "${WORK}" OUTPUT_VARIABLE ${out} ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    string(REPLACE "\r\n" "\n" ${out} "${${out}}")
    if(NOT _rc EQUAL 0)
        fail("${ARGN}: exit ${_rc}: ${${out}}${_err}")
    endif()
endmacro()

set(_melody melody.stepwise_ratio melody.leap_recovery melody.motif_recurrence melody.contour_variety melody.range_usage
    melody.pitch_entropy melody.interval_entropy melody.phrase_development pitch.range_semitones pitch.class_entropy_weighted
    pitch.class_transition_entropy pitch.unique_count pitch.repeated_ratio pitch.register_shift_jsd interval.mean_abs
    interval.leap_ratio interval.contour_reversal_rate interval.longest_repeat interval.gap_fill interval.transition_entropy
    development.motif_edit_distance development.transformation_diversity development.thematic_return_timing
    development.novelty_ratio development.repetition_balance song.melody_in_scale_time pitch.relative_register_shift_jsd
    melody.late_song_surprise melody.stepwise_ratio_v2 melody.leap_recovery_v2 melody.motif_recurrence_v2
    melody.contour_variety_v2 melody.range_usage_v2 melody.pitch_entropy_v2 melody.interval_entropy_v2
    melody.phrase_development_v2)
list(LENGTH _melody _want_rows)

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
run(_imp import "${FIXTURES}/steps.mgl" --into song --seed 7)

# ---- same plan, same seed: zero deltas; registry rows ----
run(_same studio plan diff --project song --mgl "${FIXTURES}/steps.mgl" --seed 7 --melody-metrics)
string(JSON _seed ERROR_VARIABLE _e GET "${_same}" result melody_metrics seed)
string(JSON _n ERROR_VARIABLE _e LENGTH "${_same}" result melody_metrics rows)
if(NOT _seed EQUAL 7 OR NOT _n EQUAL _want_rows)
    fail("same plan: seed '${_seed}', ${_n} rows (want 7 and ${_want_rows})")
endif()
set(_known 0)
math(EXPR _last "${_want_rows} - 1")
foreach(_i RANGE ${_last})
    list(GET _melody ${_i} _id)
    string(JSON _m ERROR_VARIABLE _e GET "${_same}" result melody_metrics rows ${_i} metric)
    string(JSON _d ERROR_VARIABLE _e GET "${_same}" result melody_metrics rows ${_i} delta)
    string(JSON _ub ERROR_VARIABLE _e GET "${_same}" result melody_metrics rows ${_i} unknown_before)
    string(JSON _ua ERROR_VARIABLE _e GET "${_same}" result melody_metrics rows ${_i} unknown_after)
    if(NOT _m STREQUAL _id)
        fail("row ${_i}: metric '${_m}', want '${_id}' (registry order, category melody)")
    endif()
    if(NOT _ub STREQUAL _ua)
        fail("row ${_m}: unknown before ${_ub}, after ${_ua} for the same plan and seed")
    elseif(_ub STREQUAL "OFF")
        math(EXPR _known "${_known} + 1")
        if(NOT _d MATCHES "^-?0([.]0+)?(e[-+]?[0-9]+)?$")
            fail("row ${_m}: delta '${_d}' for the same plan and seed (want 0)")
        endif()
    elseif(NOT _d STREQUAL "null" AND NOT _d STREQUAL "")
        fail("row ${_m}: delta '${_d}' with both sides unknown (want null)")
    endif()
endforeach()
if(_known EQUAL 0)
    fail("same plan: no metric is known on either side")
endif()

# ---- another seed changes the melody (the zero case above depends on the seed) ----
run(_other studio plan diff --project song --mgl "${FIXTURES}/steps.mgl" --seed 1 --melody-metrics)
set(_moved 0)
foreach(_i RANGE ${_last})
    string(JSON _d ERROR_VARIABLE _e GET "${_other}" result melody_metrics rows ${_i} delta)
    if(_d MATCHES "^-?[0-9.e+-]+$" AND NOT _d MATCHES "^-?0([.]0+)?(e[-+]?[0-9]+)?$")
        set(_moved 1)
    endif()
endforeach()
if(NOT _moved)
    fail("seed 1 against the seed-7 song: every delta is 0, so the seed-7 case proves nothing")
endif()

# ---- leaps: fewer steps ----
run(_leaps studio plan diff --project song --mgl "${FIXTURES}/leaps.mgl" --seed 7 --melody-metrics)
string(JSON _b ERROR_VARIABLE _e GET "${_leaps}" result melody_metrics rows 0 before)
string(JSON _a ERROR_VARIABLE _e GET "${_leaps}" result melody_metrics rows 0 after)
if(NOT _b MATCHES "^[0-9.e+-]+$" OR NOT _a MATCHES "^[0-9.e+-]+$" OR NOT _a LESS _b)
    fail("leaps: melody.stepwise_ratio after '${_a}', before '${_b}' (want after < before)")
endif()

# ---- without the flag: no block, otherwise the same result ----
run(_plain studio plan diff --project song --mgl "${FIXTURES}/steps.mgl" --seed 7)
string(JSON _has ERROR_VARIABLE _nokey GET "${_plain}" result melody_metrics)
if(NOT _nokey)
    fail("without --melody-metrics the result has melody_metrics")
endif()
string(JSON _rp GET "${_plain}" result)
string(JSON _rf GET "${_same}" result)
string(JSON _rf REMOVE "${_rf}" melody_metrics)
string(JSON _eq EQUAL "${_rp}" "${_rf}")
if(NOT _eq)
    fail("without --melody-metrics the result differs from the flagged one beyond the block")
endif()

# ---- without the flag: the stored golden ----
run(_leaps_plain studio plan diff --project song --mgl "${FIXTURES}/leaps.mgl" --seed 7)
string(JSON _now ERROR_VARIABLE _e GET "${_leaps_plain}" result)
foreach(_h from_hash to_hash)
    string(JSON _v ERROR_VARIABLE _e GET "${_now}" ${_h})
    string(LENGTH "${_v}" _len)
    if(NOT _v MATCHES "^[0-9a-f]+$" OR NOT _len EQUAL 64)
        fail("${_h} is no SHA-256: '${_v}'")
    endif()
    string(JSON _now ERROR_VARIABLE _e SET "${_now}" ${_h} "\"(the stored song)\"")
endforeach()
set(_golden_file "${FIXTURES}/golden_plan_diff.json")
if(UPDATE)
    file(WRITE "${_golden_file}" "${_now}\n")
elseif(NOT EXISTS "${_golden_file}")
    fail("the golden ${_golden_file} is missing")
else()
    file(READ "${_golden_file}" _golden)
    string(JSON _eq ERROR_VARIABLE _e EQUAL "${_golden}" "${_now}")
    if(NOT _eq)
        fail("without --melody-metrics the diff of leaps.mgl is not the stored one: ${_now}")
    endif()
endif()

if(_failures GREATER 0)
    message(FATAL_ERROR "mg2304_plan_diff: ${_failures} failure(s)")
endif()
message(STATUS "mg2304_plan_diff: OK (${_want_rows} melody rows, ${_known} known)")
