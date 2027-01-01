# MG-3629..3633 cli.experiment_lifecycle: `midigenesis lifecycle` end to end on synthetic observations.
#   1. run a three-step plan (two singles, a joint choice when both lose) with one worker: exit 0, retained;
#   2. the same plan with two workers in a fresh workspace gives a byte-identical result.json;
#   3. cancel after a partial run: exit 7, paused; status says paused; inspect says incomplete; resume completes;
#   4. a missing observation leaves the joint unresolved: exit 7, inspect lists it; a changed plan in the same
#      workspace is refused as stale (exit 7);
#   5. report over the runs: one title, zero first-time strict titles, forecast withheld;
#   6. credit without a proposal is refused (exit 7);
#   7. MG-4144: an option that a verb doesn't have, a missing value and a repeated option are refused (exit 2) by name,
#      and `cancel W --dry-run` leaves W as it was.
#   cmake -DEXE=<midigenesis> -DWORK=<scratch dir> -P lifecycle_cli.cmake
cmake_minimum_required(VERSION 3.25)
foreach(_v EXE WORK)
    if(NOT ${_v})
        message(FATAL_ERROR "lifecycle_cli: pass -D${_v}=...")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/obs")
set(_failures 0)
macro(fail msg)
    message("FAIL ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()
string(SHA256 PS "parent-source")
string(SHA256 PM "parent-midi")
string(SHA256 IA "input-a")
string(SHA256 IB "input-b")
string(SHA256 IJ "input-joint")
string(SHA256 MA "midi-a")
string(SHA256 MB "midi-b")
string(SHA256 MJ "midi-joint")

function(observation input midi chart mid cdelta mdelta preds)
    file(WRITE "${WORK}/obs/${input}.json"
        "{\"schema\":\"mg.experiment.observation/1\",\"input_sha256\":\"${input}\",\"state\":\"completed\",\"scored\":true,"
        "\"chart\":${chart},\"midi\":${mid},\"chart_delta\":${cdelta},\"midi_delta\":${mdelta},\"eligible\":false,"
        "\"strict\":false,\"source_sha256\":\"${midi}\",\"midi_sha256\":\"${midi}\",\"predicates\":[${preds}]}")
endfunction()
observation(${IA} ${MA} 0.79768 0.79 -0.01256 -0.01 "\"scored\",\"loss\"")
observation(${IB} ${MB} 0.79768 0.795 -0.01256 -0.005 "\"scored\",\"loss\"")
observation(${IJ} ${MJ} 0.81515 0.805 0.00491 0.005 "\"scored\",\"dual\"")

function(write_plan file question)
    file(WRITE "${file}"
        "{\"schema\":\"mg.experiment.controller/1\",\"title\":\"124\",\"question\":\"${question}\","
        "\"parent\":{\"source_sha256\":\"${PS}\",\"midi_sha256\":\"${PM}\"},\"steps\":["
        "{\"id\":\"single_a\",\"input_sha256\":\"${IA}\"},"
        "{\"id\":\"single_b\",\"input_sha256\":\"${IB}\"},"
        "{\"id\":\"joint\",\"input_sha256\":\"${IJ}\",\"when\":[{\"step\":\"single_a\",\"predicate\":\"loss\"},"
        "{\"step\":\"single_b\",\"predicate\":\"loss\"}]}]}")
endfunction()
write_plan("${WORK}/plan.json" "Piano linked choice")
write_plan("${WORK}/plan2.json" "Another question")

function(lc out_rc out_text)
    execute_process(COMMAND "${EXE}" lifecycle ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 120)
    set(${out_rc} "${rc}" PARENT_SCOPE)
    set(${out_text} "${o}${e}" PARENT_SCOPE)
endfunction()

# 1 and 2
lc(rc out run "${WORK}/plan.json" --workspace "${WORK}/w1" --observations "${WORK}/obs" --workers 1)
if(NOT rc EQUAL 0 OR NOT out MATCHES "\"decision\": \"retain\"")
    fail("serial run: rc=${rc} ${out}")
endif()
lc(rc out run "${WORK}/plan.json" --workspace "${WORK}/w2" --observations "${WORK}/obs" --workers 2 --cache "${WORK}/cache")
file(READ "${WORK}/w1/result.json" r1)
file(READ "${WORK}/w2/result.json" r2)
if(NOT rc EQUAL 0 OR NOT r1 STREQUAL r2)
    fail("two workers differ from serial: rc=${rc}")
endif()
# 3 (a first run with one observation missing gives the workspace a record to cancel)
file(MAKE_DIRECTORY "${WORK}/obs-partial")
file(COPY "${WORK}/obs/${IA}.json" DESTINATION "${WORK}/obs-partial")
lc(rc out run "${WORK}/plan.json" --workspace "${WORK}/w3" --observations "${WORK}/obs-partial")
lc(rc out cancel "${WORK}/w3")
lc(rc out run "${WORK}/plan.json" --workspace "${WORK}/w3" --observations "${WORK}/obs")
if(NOT rc EQUAL 7)
    fail("cancelled run should exit 7: rc=${rc} ${out}")
endif()
lc(rc out status "${WORK}/w3")
if(NOT out MATCHES "\"state\": \"paused\"")
    fail("status after cancel: ${out}")
endif()
lc(rc out inspect "${WORK}/w3")
if(NOT out MATCHES "\"complete\": false")
    fail("inspect after cancel: ${out}")
endif()
lc(rc out run "${WORK}/plan.json" --workspace "${WORK}/w3" --observations "${WORK}/obs")
lc(rc2 out2 inspect "${WORK}/w3")
if(NOT rc EQUAL 0 OR NOT out2 MATCHES "\"complete\": true")
    fail("resume after cancel: rc=${rc} ${out2}")
endif()
# 4
lc(rc out run "${WORK}/plan.json" --workspace "${WORK}/w4" --observations "${WORK}/obs-partial")
lc(rc2 out2 inspect "${WORK}/w4")
if(NOT rc EQUAL 7 OR NOT out2 MATCHES "\"complete\": false" OR NOT out2 MATCHES "joint")
    fail("missing observation: rc=${rc} ${out2}")
endif()
lc(rc out run "${WORK}/plan2.json" --workspace "${WORK}/w4" --observations "${WORK}/obs")
if(NOT rc EQUAL 7 OR NOT out MATCHES "experiment.stale_plan")
    fail("stale plan: rc=${rc} ${out}")
endif()
# 5
lc(rc out report "${WORK}/w1" "${WORK}/w2" "${WORK}/w3" --engineer-hours 1 --elapsed-hours 1)
if(NOT rc EQUAL 0 OR NOT out MATCHES "\"unique_titles\": 1" OR NOT out MATCHES "\"first_time_strict\": 0"
   OR NOT out MATCHES "withheld")
    fail("report: rc=${rc} ${out}")
endif()
# 6
file(WRITE "${WORK}/verdict.json" "{\"schema\":\"mg.accept.verdict/1\",\"title\":\"124\",\"verdict\":\"strict pass\",\"rules_stamp\":\"128-142+RG7\",\"hashes\":{\"final\":{\"source\":\"${MJ}\",\"midi\":\"${MJ}\"}},\"records\":[{\"reference\":\"parent\",\"delta\":{\"chart\":0.01,\"midi\":0.01}},{\"reference\":\"original\",\"delta\":{\"chart\":0.01,\"midi\":0.01}}],\"sound\":{\"decision\":\"not_required\"}}")
lc(rc out credit "${WORK}/w1" "${WORK}/verdict.json")
if(NOT rc EQUAL 7)
    fail("credit without a proposal: rc=${rc} ${out}")
endif()
# 7
function(refused option)  # refused(OPTION args...): exit 2, OPTION named, nothing made
    execute_process(COMMAND "${EXE}" lifecycle ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    string(FIND "${err}" "${option}" at)
    if(NOT rc EQUAL 2 OR at EQUAL -1 OR EXISTS "${WORK}/w7")
        message("FAIL lifecycle ${ARGN}: exit ${rc}, wanted 2 and ${option}: ${out}${err}")
        math(EXPR n "${_failures} + 1")
        set(_failures ${n} PARENT_SCOPE)
    endif()
endfunction()
file(REMOVE_RECURSE "${WORK}/w6")
file(COPY "${WORK}/w4/" DESTINATION "${WORK}/w6")
function(files var)
    file(GLOB_RECURSE all RELATIVE "${WORK}/w6" "${WORK}/w6/*")
    list(SORT all)
    foreach(f IN LISTS all)
        file(SHA256 "${WORK}/w6/${f}" h)
        list(APPEND state "${f}=${h}")
    endforeach()
    set(${var} "${state}" PARENT_SCOPE)
endfunction()
files(before)
refused("--dry-run" cancel "${WORK}/w6" --dry-run)
refused("--force" status "${WORK}/w6" --force)
refused("--json" inspect "${WORK}/w6" --json)
refused("--budgett" run "${WORK}/plan.json" --workspace "${WORK}/w7" --observations "${WORK}/obs" --budgett 5)
refused("--cache" run "${WORK}/plan.json" --workspace "${WORK}/w7" --observations "${WORK}/obs" --cache)
refused("--workers" run "${WORK}/plan.json" --workspace "${WORK}/w7" --observations "${WORK}/obs" --workers 1 --workers 2)
refused("--rules" credit "${WORK}/w6" "${WORK}/verdict.json" --rules X)
refused("--hours" report "${WORK}/w6" --hours 1)
files(after)
if(NOT before STREQUAL after)
    fail("a refused line changed the workspace: ${before} / ${after}")
endif()
if(_failures GREATER 0)
    message(FATAL_ERROR "lifecycle_cli: ${_failures} failure(s)")
endif()
message("lifecycle_cli: OK")
