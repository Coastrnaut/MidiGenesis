# MG-3592 T012 cli.proof_d_record: `studio proof-d record` on a synthetic project (no provider, no real call, 0 USD).
#  - three proof D calls and one proof B call, one D call whose sent hash differs from its preview hash, a weekly stop
#    in the refusal log, outcomes for two calls -> rows 3, d_sends 3, budget 4 of 24, outcome mismatch, stop rule named;
#  - the summary and record.json hold hashes only (no reply text: the fixture has none to copy);
#  - a budget with five D sends -> outcome over_cap and a proofd.over_cap warning (reported, never hidden);
#  - a project without call records -> studio.refused.proofd.no_audit (exit 7); no budget ->
#    studio.refused.proofd.no_budget (exit 7); no --run -> studio.usage.proofd (exit 2).
#  - MG-4716: a calls.jsonl that also holds a Claude API route record (mg.studio_api_call/1) is refused gen.arms_mixed
#    (exit 4, as the command's parse refusals) naming both arms, before any row; nothing is written for that run.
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

run(out 0 studio proof-d record "${FIX}/project" --budget "${FIX}/budget-ok.jsonl" --run r1 --outcomes "${FIX}/outcomes.jsonl"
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
    string(JSON _n ERROR_VARIABLE _e LENGTH "${rec}" refusal_stops)
    if(NOT _n STREQUAL "1")
        fail("the stop list has the weekly stop only: got '${_n}' ${_e}")
    endif()
    expect("${rec}" "cli.usage.weekly_stop" "the stop is the weekly stop" refusal_stops 0 code)
endif()

run(over 0 studio proof-d record "${FIX}/project" --budget "${FIX}/budget-over.jsonl" --run r2 --out "${WORK}/out" --json)
expect("${over}" "over_cap" "five D sends" result outcome)
expect("${over}" "ON" "over cap flag" result over_cap)
if(NOT over MATCHES "proofd.over_cap")
    fail("over-cap warning missing")
endif()

# MG-4775: a line that was cut off counts as one used send of D and in all, is named, and is not a fifth send of D.
file(READ "${FIX}/budget-ok.jsonl" budget)
string(REGEX REPLACE "[\r\n]+$" "" budget "${budget}")
file(WRITE "${WORK}/budget-cut.jsonl" "${budget}\n{\"call_number\":9,\"proj")
run(cut 0 studio proof-d record "${FIX}/project" --budget "${WORK}/budget-cut.jsonl" --run r5 --out "${WORK}/out" --json)
expect("${cut}" "4" "D sends with a cut-off line" result d_sends)
expect("${cut}" "5" "budget total with a cut-off line" result budget_total)
expect("${cut}" "OFF" "a cut-off line is not over cap" result over_cap)
file(READ "${WORK}/out/r5/record.json" rec)
expect("${rec}" "1" "cut-off lines named" budget_cut_off_lines)
file(WRITE "${WORK}/budget-damaged.jsonl" "${budget}\nnot a row\n")
run(damaged 7 studio proof-d record "${FIX}/project" --budget "${WORK}/budget-damaged.jsonl" --run r6 --out "${WORK}/out" --json)
if(NOT damaged MATCHES "line 5 of budget-damaged.jsonl is damaged")
    fail("the damaged line is not named: ${damaged}")
endif()

run(noaudit 7 studio proof-d record "${WORK}/empty" --budget "${FIX}/budget-ok.jsonl" --run r3 --out "${WORK}/out" --json)
expect("${noaudit}" "studio.refused.proofd.no_audit" "no audit" error code)
run(nobudget 7 studio proof-d record "${FIX}/project" --budget "${WORK}/none.jsonl" --run r4 --out "${WORK}/out" --json)
expect("${nobudget}" "studio.refused.proofd.no_budget" "no budget" error code)
run(norun 2 studio proof-d record "${FIX}/project" --budget "${FIX}/budget-ok.jsonl" --json)
expect("${norun}" "studio.usage.proofd" "no run" error code)

# MG-4716 (FR-005): records of two arms are never read as one set.
file(COPY "${FIX}/project/" DESTINATION "${WORK}/mixed")
file(APPEND "${WORK}/mixed/provider/claude-cli/calls.jsonl"
     "{\"schema\":\"mg.studio_api_call/1\",\"event\":\"open\",\"call\":1,\"id\":\"api-call-1\",\"route\":\"api\",\"arm\":\"api/create-v1/claude-test-model\",\"at\":1}\n")
run(mixed 4 studio proof-d record "${WORK}/mixed" --budget "${FIX}/budget-ok.jsonl" --run r5 --out "${WORK}/out" --json)
expect("${mixed}" "gen.arms_mixed" "mixed arms" error code)
string(JSON _msg ERROR_VARIABLE _e GET "${mixed}" error message)
if(NOT _msg MATCHES "api/create-v1/claude-test-model" OR NOT _msg MATCHES "cli")
    fail("the refusal names both arms: '${_msg}' ${_e}")
endif()
if(EXISTS "${WORK}/out/r5")
    fail("a refused mixed set wrote a record")
endif()

if(_failures EQUAL 0)
    message("proof_d_record: OK")
else()
    message(FATAL_ERROR "proof_d_record: ${_failures} failure(s)")
endif()
