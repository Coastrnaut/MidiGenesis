# Group 4 end-to-end (MG-2715, brief step 3b): the person's way through the real `studio` binary, offline mock, 0 USD.
# Input: `studio auto run --stop {"revision_cap":1,"fresh_samples":true} --budget {"evaluations":4}` on an imported song.
# Visible result: exit 0, outcome "revision_cap+budget_evaluations", 4 evaluations, the provider requests of the repair
# phase only (equal to the same run without fresh samples). Stored: `auto log --run N` in a new process shows the run's
# records with an intact hash chain and fresh steps; a later run (restart) leaves run 1's stored log byte for byte, and
# the same arguments give the same answer (nothing lost, nothing sent twice). Refusal: fresh samples on the album loop
# without a budget are not the subject here; fresh_samples with revision_cap 0 is refused with exit 2 and nothing stored.
# KILL: the same run is killed at the 1st..12th change in its project folder (tests/cli/kill_at_write.cmake; more starts under load),
# at least once after it stored its run; every stored run keeps an intact chain and is
# finished or named unfinished, run 1's log is unchanged and the next full run gives the reference answer.
# Planted: a result whose outcome names only the fresh end fails the outcome check.
# Inputs: -DWS= -DSCRIPTS= (the MG-758 mock scripts) -DFIXTURES= -DWORK=
cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/../kill_at_write.cmake")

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
string(JSON _restart_run ERROR_VARIABLE _e GET "${o2}" result run)

# KILL (brief 3b, template field KILL): the process is killed in the middle of a run (at a stored write, see below),
# at twelve points or more, and at least one kill must come after the run was stored (else the test fails); then the same command is started again. Whatever the kill point: every run the workspace holds has
# an intact stored chain and is either finished or named unfinished (orch.auto.run_unknown "has no finished loop run");
# run 1's stored log is unchanged; the next full run gives the reference answer with the same provider requests
# (nothing sent twice, nothing lost, nothing older written back).
set(_kills 0)
# The run is killed at a stored write, not after a fixed time: the macOS run of 2026-12-24 ended every start before even
# 0.1 s, and on Windows the gate-4b time points (0.1-3.2 s) killed only before the write (0.6 s) or not at all (0.8 s).
# tests/cli/kill_at_write.cmake starts the run and kills it at the n-th change it sees in the project folder (n = 1..12);
# the first changes may be the store opening, so a range of n is used, and the check below still requires that a killed
# start had stored its run.
set(_ok_starts 0)
set(_points 1 2 3 4 5 6 7 8 9 10 11 12)
# Under load several changes fall between two looks of the watcher (3 to 6 are seen instead of 5 to 8), so all twelve
# points can kill before the run is stored or not at all (macOS, 2026-12-25: 20 of 352 copies). Then more starts are made,
# at changes 3 to 6, until one killed start had stored its run; at most 40 more.
foreach(_more RANGE 1 10)
    list(APPEND _points 3 4 5 6)
endforeach()
set(_n_points 0)
foreach(_t IN LISTS _points)
    if(_n_points GREATER_EQUAL 12)
        set(_stored 0)
        math(EXPR _first "${_restart_run} + 1")
        math(EXPR _last "${_restart_run} + ${_n_points}")
        foreach(_r RANGE ${_first} ${_last})
            run(_lr _lrc studio auto log --project "${_p}" --run ${_r} --json)
            if(_lrc EQUAL 0)
                math(EXPR _stored "${_stored} + 1")
            endif()
        endforeach()
        if(_stored GREATER _ok_starts)
            break()
        endif()
    endif()
    math(EXPR _n_points "${_n_points} + 1")
    kill_at_write(_kw WATCH "${_p}" AT ${_t} WORK "${WORK}/kill-${_n_points}" CWD "${WORK}"
        COMMAND "${WS}" studio auto run ${_common} --stop "{\"revision_cap\":1,\"fresh_samples\":true}" --budget "{\"evaluations\":4}")
    set(_ko "${_kw_OUT}")
    set(_ke "")
    if(_kw MATCHES "^killed")
        set(_krc "terminated: ${_kw}")
    else()
        set(_krc "${_kw_EXIT}")
    endif()
    if(_krc STREQUAL "0")
        math(EXPR _ok_starts "${_ok_starts} + 1")
    elseif(_krc MATCHES "terminated|timeout")
        math(EXPR _kills "${_kills} + 1")
    elseif(NOT _krc EQUAL 0)
        # A start that ended by itself with an error must name it (a refusal after an earlier kill is allowed, a silent
        # failure is not).
        string(JSON _kcode ERROR_VARIABLE _kerr GET "${_ko}" error code)
        if(_kerr OR _kcode STREQUAL "")
            fail("kill: the start killed at change ${_t} ended with ${_krc} and no named error: ${_ko} ${_ke}")
        endif()
        message(STATUS "kill at change ${_t}: the start was refused with ${_kcode}")
    endif()
    message(STATUS "kill at change ${_t}: ${_kw} (result '${_krc}')")
endforeach()
math(EXPR _k "${_restart_run} + 1")
set(_unfinished 0)
set(_found 0)
set(_kept_runs "")
# Every start takes at most one run number; a killed start may leave a number without its session (named
# orch.auto.run_unknown), so a gap doesn't end the count.
math(EXPR _k_end "${_restart_run} + ${_n_points}")
while(NOT _k GREATER _k_end)
    run(lk lkrc studio auto log --project "${_p}" --run ${_k} --json)
    if(NOT lkrc EQUAL 0)
        string(JSON _lc ERROR_VARIABLE _e GET "${lk}" error code)
        if(NOT _lc STREQUAL "orch.auto.run_unknown")
            fail("kill: run ${_k} can't be read and is not named unknown: ${lk}")
        endif()
        math(EXPR _k "${_k} + 1")
        continue()
    endif()
    math(EXPR _found "${_found} + 1")
    list(APPEND _kept_runs ${_k})
    set(_kept_log_${_k} "${lk}")
    string(JSON _ki ERROR_VARIABLE _e GET "${lk}" result chain intact)
    if(NOT _ki)
        fail("kill: the stored chain of run ${_k} is broken: ${lk}")
    endif()
    run(sk skrc studio auto status --project "${_p}" --run ${_k} --json)
    if(NOT skrc EQUAL 0)
        string(JSON _kc ERROR_VARIABLE _e GET "${sk}" error code)
        if(NOT _kc STREQUAL "orch.auto.run_unknown")
            fail("kill: run ${_k} is neither finished nor named unfinished: ${sk}")
        endif()
        math(EXPR _unfinished "${_unfinished} + 1")
    endif()
    math(EXPR _k "${_k} + 1")
endwhile()
message(STATUS "kill: ${_kills} of ${_n_points} starts killed, ${_found} runs stored, ${_unfinished} of them unfinished and named")
# The step only counts when a start was really killed, and killed after it had written its run (a stored run more than
# the starts that finished): otherwise nothing was tested.
if(_kills LESS 1)
    fail("kill: no start was killed (every run ended before its time limit), so the kill step tested nothing")
elseif(NOT _found GREATER _ok_starts)
    fail("kill: no killed start had stored its run (${_found} runs for ${_ok_starts} finished starts), so no kill came after a write")
endif()
run(o3 rc3 studio auto run ${_common} --stop "{\"revision_cap\":1,\"fresh_samples\":true}" --budget "{\"evaluations\":4}")
foreach(_k outcome evaluations provider_requests iterations)
    string(JSON _a ERROR_VARIABLE _ea GET "${o}" result ${_k})
    string(JSON _b ERROR_VARIABLE _eb GET "${o3}" result ${_k})
    if(NOT rc3 EQUAL 0 OR NOT _a STREQUAL "${_b}")
        fail("after the kills: ${_k} '${_a}' then '${_b}' (exit ${rc3}): ${o3}")
    endif()
endforeach()
run(l1c lrc3 studio auto log --project "${_p}" --run ${_run} --json)
if(NOT l1c STREQUAL l1)
    fail("after the kills: the stored log of run ${_run} changed")
endif()
# Nothing older is written back: every run stored before the restart reads the same after it.
foreach(_k IN LISTS _kept_runs)
    run(lk2 lkrc2 studio auto log --project "${_p}" --run ${_k} --json)
    if(NOT lk2 STREQUAL "${_kept_log_${_k}}")
        fail("after the restart: the stored log of killed or earlier run ${_k} changed")
    endif()
endforeach()
string(JSON _run3 ERROR_VARIABLE _e GET "${o3}" result run)

# A refused setting stores nothing: exit 2 or the options error, and no new run.
run(ob rcb studio auto run ${_common} --stop "{\"revision_cap\":0,\"fresh_samples\":true}" --budget "{\"evaluations\":4}")
string(JSON _code ERROR_VARIABLE _e GET "${ob}" error code)
if(rcb EQUAL 0 OR NOT _code STREQUAL "orch.auto.loop.options")
    fail("revision_cap 0: exit ${rcb}, code '${_code}': ${ob}")
endif()
math(EXPR _next "${_run3} + 1")
run(ln lrcn studio auto log --project "${_p}" --run ${_next} --json)
if(lrcn EQUAL 0)
    fail("revision_cap 0: a run ${_next} was stored although the settings were refused")
endif()

if(_failures GREATER 0)
    message(FATAL_ERROR "auto_fresh_end_to_end: ${_failures} failure(s)")
endif()
message(STATUS "auto_fresh_end_to_end: OK")
