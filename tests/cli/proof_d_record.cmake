# MG-3592 T012 cli.proof_d_record: `studio proof-d record` on a synthetic project (no provider, no real call, 0 USD).
#  - three proof D calls and one proof B call, one D call whose sent hash differs from its preview hash, a weekly stop
#    in the refusal log, outcomes for two calls -> rows 3, d_sends 3, budget 4 of 24, outcome mismatch, stop rule named;
#  - the summary and record.json hold hashes only (no reply text: the fixture has none to copy);
#  - a budget with five D sends -> outcome over_cap and a proofd.over_cap warning (reported, never hidden);
#  - a project without call records -> studio.refused.proofd.no_audit (exit 7); no budget ->
#    studio.refused.proofd.no_budget (exit 7); no --run -> studio.usage.proofd (exit 2).
# Inputs: -DCORE= (midigenesis_studio_core) -DFIX= (tests/fixtures/proof_d/record) -DWORK=
cmake_minimum_required(VERSION 3.25)

set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/empty")

function(run out_var want_rc)
    execute_process(COMMAND "${CORE}" ${ARGN} OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    if(NOT _rc EQUAL want_rc)
        message(STATUS "FAIL: exit ${_rc}, want ${want_rc}: ${ARGN}\n${_out}${_err}")
        set(_failures 1 PARENT_SCOPE)
    endif()
    set(${out_var} "${_out}" PARENT_SCOPE)
endfunction()
macro(expect json want what)
    string(JSON _v ERROR_VARIABLE _e GET "${json}" ${ARGN})
    if(NOT _v STREQUAL "${want}")
        fail("${what}: got '${_v}', want '${want}' ${_e}")
    endif()
endmacro()

run(out 0 proof-d record "${FIX}/project" --budget "${FIX}/budget-ok.jsonl" --run r1 --outcomes "${FIX}/outcomes.jsonl"
    --out "${WORK}/out" --json)
expect("${out}" "mg.proofd.record/1" "schema" result schema)
expect("${out}" "mismatch" "a sent hash that differs from the preview" result outcome)
expect("${out}" "3" "D attempts" result attempts)
expect("${out}" "3" "D sends" result d_sends)
expect("${out}" "4" "budget total" result budget_total)
expect("${out}" "OFF" "not over cap" result over_cap)
expect("${out}" "cli.usage.weekly_stop" "the stop rule" result stop_rule)
string(JSON summary GET "${out}" result summary)
if(NOT summary MATCHES "D sends 3 of 4; proof budget 4 of 24")
    fail("summary counts: ${summary}")
endif()
if(NOT EXISTS "${WORK}/out/r1/record.json")
    fail("record.json not written")
else()
    file(READ "${WORK}/out/r1/record.json" rec)
    expect("${rec}" "applied" "outcome of call 1" rows 0 outcome)
    expect("${rec}" "not_recorded" "call 3 has no outcome" rows 2 outcome)
    expect("${rec}" "OFF" "call 3 sent differs" rows 2 sent_matches_preview)
    expect("${rec}" "entered" "reading source" rows 0 usage source)
    expect("${rec}" "1" "the stop list has the weekly stop only" refusal_stops LENGTH)
endif()

run(over 0 proof-d record "${FIX}/project" --budget "${FIX}/budget-over.jsonl" --run r2 --out "${WORK}/out" --json)
expect("${over}" "over_cap" "five D sends" result outcome)
expect("${over}" "ON" "over cap flag" result over_cap)
if(NOT over MATCHES "proofd.over_cap")
    fail("over-cap warning missing")
endif()

run(noaudit 7 proof-d record "${WORK}/empty" --budget "${FIX}/budget-ok.jsonl" --run r3 --out "${WORK}/out" --json)
expect("${noaudit}" "studio.refused.proofd.no_audit" "no audit" error code)
run(nobudget 7 proof-d record "${FIX}/project" --budget "${WORK}/none.jsonl" --run r4 --out "${WORK}/out" --json)
expect("${nobudget}" "studio.refused.proofd.no_budget" "no budget" error code)
run(norun 2 proof-d record "${FIX}/project" --budget "${FIX}/budget-ok.jsonl" --json)
expect("${norun}" "studio.usage.proofd" "no run" error code)

if(_failures EQUAL 0)
    message("proof_d_record: OK")
else()
    message(FATAL_ERROR "proof_d_record: ${_failures} failure(s)")
endif()
