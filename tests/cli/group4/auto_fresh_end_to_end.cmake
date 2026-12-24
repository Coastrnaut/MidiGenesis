# Group 4 end-to-end (MG-2715, brief step 3b): the person's way through the real `studio` binary, offline mock, 0 USD.
# Input: `studio auto run --stop {"revision_cap":1,"fresh_samples":true} --budget {"evaluations":4}` on an imported song.
# Visible result: exit 0, outcome "revision_cap+budget_evaluations", 4 evaluations, the provider requests of the repair
# phase only (equal to the same run without fresh samples). Stored: `auto log --run N` in a new process shows the run's
# records with an intact hash chain and fresh steps; a later run (restart) leaves run 1's stored log byte for byte, and
# the same arguments give the same answer (nothing lost, nothing sent twice). Refusal: fresh samples on the album loop
# without a budget are not the subject here; fresh_samples with revision_cap 0 is refused with exit 2 and nothing stored.
# Planted: a result whose outcome names only the fresh end fails the outcome check.
# Inputs: -DWS= -DSCRIPTS= (the MG-758 mock scripts) -DFIXTURES= -DWORK=
cmake_minimum_required(VERSION 3.25)

set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(run out_var rc_var)
    execute_process(COMMAND "${WS}" ${ARGN} OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc WORKING_DIRECTORY "${WORK}")
    string(REPLACE "\r\n" "\n" _out "${_out}")
    set(${out_var} "${_out}" PARENT_SCOPE)
    set(${rc_var} "${_rc}" PARENT_SCOPE)
endfunction()

# The acceptance predicate on the visible answer.
function(outcome_is envelope want out)
    set(${out} OFF PARENT_SCOPE)
    string(JSON _o ERROR_VARIABLE _e GET "${envelope}" result outcome)
    if(NOT _e AND _o STREQUAL "${want}")
        set(${out} ON PARENT_SCOPE)
    endif()
endfunction()

set(_p "${WORK}/p")
run(_o _rc import "${FIXTURES}/album/01_ignition.mgl" --into "${_p}" --json)
if(NOT _rc EQUAL 0)
    fail("import: exit ${_rc}: ${_o}")
endif()
set(_common --project "${_p}" --provider mock --mock-script "${SCRIPTS}/breaking_repair.json" --seed 1 --clock 2026-01-01T00:00:00Z --json)

# Without fresh samples: the repair phase alone (the reference for provider requests).
run(o0 rc0 studio auto run ${_common} --stop "{\"revision_cap\":1}" --budget "{\"evaluations\":4}")
string(JSON _req0 ERROR_VARIABLE _e GET "${o0}" result provider_requests)
outcome_is("${o0}" "revision_cap" _ok0)
if(NOT rc0 EQUAL 0 OR NOT _ok0)
    fail("repair only: exit ${rc0}, want outcome revision_cap: ${o0}")
endif()

# The person's run with fresh samples.
run(o rc studio auto run ${_common} --stop "{\"revision_cap\":1,\"fresh_samples\":true}" --budget "{\"evaluations\":4}")
outcome_is("${o}" "revision_cap+budget_evaluations" _ok)
string(JSON _run ERROR_VARIABLE _e1 GET "${o}" result run)
string(JSON _ev ERROR_VARIABLE _e2 GET "${o}" result evaluations)
string(JSON _req ERROR_VARIABLE _e3 GET "${o}" result provider_requests)
string(JSON _main ERROR_VARIABLE _e4 GET "${o}" result main_unchanged)
message(STATUS "fresh run: outcome ok=${_ok}, run ${_run}, evaluations ${_ev}, provider requests ${_req} (repair only ${_req0})")
if(NOT rc EQUAL 0 OR NOT _ok OR _e1 OR NOT _ev EQUAL 4 OR NOT _req STREQUAL "${_req0}" OR NOT _main)
    fail("fresh run: exit ${rc}, want revision_cap+budget_evaluations, 4 evaluations, ${_req0} provider requests, main unchanged: ${o}")
endif()
string(JSON _planted ERROR_VARIABLE _e SET "${o}" result outcome "\"budget_evaluations\"")
outcome_is("${_planted}" "revision_cap+budget_evaluations" _pok)
if(_pok)
    fail("planted: an outcome naming only the fresh end passed the outcome check")
endif()

# What is stored, read back by a new process.
run(l1 lrc studio auto log --project "${_p}" --run ${_run} --json)
string(JSON _intact ERROR_VARIABLE _e GET "${l1}" result chain intact)
string(JSON _nrec ERROR_VARIABLE _e5 LENGTH "${l1}" result records)
string(FIND "${l1}" "\"fresh\"" _fresh_at)
if(NOT lrc EQUAL 0 OR NOT _intact OR _e5 OR _nrec LESS 1 OR _fresh_at LESS 0)
    fail("stored log of run ${_run}: exit ${lrc}, chain intact '${_intact}', ${_nrec} records, fresh step found at ${_fresh_at}: ${l1}")
endif()

# Restart: a later run with the same arguments gives the same answer; run 1's stored log is unchanged.
run(o2 rc2 studio auto run ${_common} --stop "{\"revision_cap\":1,\"fresh_samples\":true}" --budget "{\"evaluations\":4}")
foreach(_k outcome evaluations provider_requests iterations)
    string(JSON _a ERROR_VARIABLE _ea GET "${o}" result ${_k})
    string(JSON _b ERROR_VARIABLE _eb GET "${o2}" result ${_k})
    if(NOT rc2 EQUAL 0 OR NOT _a STREQUAL "${_b}")
        fail("restart: ${_k} '${_a}' then '${_b}' (exit ${rc2})")
    endif()
endforeach()
run(l1b lrc2 studio auto log --project "${_p}" --run ${_run} --json)
if(NOT l1b STREQUAL l1)
    fail("restart: the stored log of run ${_run} changed after a later run")
endif()

# A refused setting stores nothing: exit 2 or the options error, and no new run.
run(ob rcb studio auto run ${_common} --stop "{\"revision_cap\":0,\"fresh_samples\":true}" --budget "{\"evaluations\":4}")
string(JSON _code ERROR_VARIABLE _e GET "${ob}" error code)
if(rcb EQUAL 0 OR NOT _code STREQUAL "orch.auto.loop.options")
    fail("revision_cap 0: exit ${rcb}, code '${_code}': ${ob}")
endif()
math(EXPR _next "${_run} + 2")
run(ln lrcn studio auto log --project "${_p}" --run ${_next} --json)
if(lrcn EQUAL 0)
    fail("revision_cap 0: a run ${_next} was stored although the settings were refused")
endif()

if(_failures GREATER 0)
    message(FATAL_ERROR "auto_fresh_end_to_end: ${_failures} failure(s)")
endif()
message(STATUS "auto_fresh_end_to_end: OK")
