# Group 4 end-to-end (MG-2715, brief step 3b): the person's way through the real `studio` binary, offline mock, 0 USD.
# Input: `studio auto run --stop {"revision_cap":1,"fresh_samples":true} --budget {"evaluations":4}` on an imported song.
# Visible result: exit 0, outcome "revision_cap+budget_evaluations", 4 evaluations, the provider requests of the repair
# phase only (equal to the same run without fresh samples). Stored: `auto log --run N` in a new process shows the run's
# records with an intact hash chain and fresh steps; a later run (restart) leaves run 1's stored log byte for byte, and
# the same arguments give the same answer (nothing lost, nothing sent twice). Refusal: fresh samples on the album loop
# without a budget are not the subject here; fresh_samples with revision_cap 0 is refused with exit 2 and nothing stored.
# KILL: the same run is killed at many points (execute_process TIMEOUT), at least once after it stored its run; every stored run keeps an intact chain and is
# finished or named unfinished, run 1's log is unchanged and the next full run gives the reference answer.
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

# Milliseconds since the epoch (string(TIMESTAMP) %f gives microseconds).
function(now_ms out_var)
    string(TIMESTAMP _s "%s" UTC)
    string(TIMESTAMP _f "%f" UTC)
    string(REGEX REPLACE "^0+([0-9])" "\\1" _f "${_f}")
    math(EXPR _ms "${_s} * 1000 + ${_f} / 1000")
    set(${out_var} ${_ms} PARENT_SCOPE)
endfunction()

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

# The person's run with fresh samples (timed: its length places the kill points below).
now_ms(_t0)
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
now_ms(_t1)
math(EXPR _full_ms "${_t1} - ${_t0}")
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

# KILL (brief 3b, template field KILL): the process is killed in the middle of a run (execute_process TIMEOUT ends it),
# at many points, and at least one kill must come after the run was stored (else the test fails); then the same command is started again. Whatever the kill point: every run the workspace holds has
# an intact stored chain and is either finished or named unfinished (orch.auto.run_unknown "has no finished loop run");
# run 1's stored log is unchanged; the next full run gives the reference answer with the same provider requests
# (nothing sent twice, nothing lost, nothing older written back).
set(_kills 0)
# Kill points: fixed ones, dense between 0.3 and 2.4 s, so that one lands after the run is stored on a loaded machine
# (gate 4b: every kill up to 0.8 s came before the write and 1.6 s already finished), plus points at 10%..120% of the
# timed full run above, so that one lands between the stored write and the end on a fast machine too (the macOS run of
# 2026-12-24: every start ended before 0.1 s). A script run by `cmake -P` cannot watch a process it started in the
# background (execute_process waits for its children), so the kill can only be a time limit, placed from the run's own
# measured length.
set(_points 0.1 0.2 0.3 0.4 0.6 0.8 1.0 1.2 1.4 1.6 2.0 2.4 3.2)
foreach(_pc 10 20 30 40 50 60 70 80 85 90 95 100 110 120)
    math(EXPR _ms "${_full_ms} * ${_pc} / 100")
    if(_ms LESS 10)
        set(_ms 10)
    endif()
    math(EXPR _sec "${_ms} / 1000")
    math(EXPR _frac "${_ms} % 1000")
    string(LENGTH "${_frac}" _len)
    if(_len EQUAL 1)
        set(_frac "00${_frac}")
    elseif(_len EQUAL 2)
        set(_frac "0${_frac}")
    endif()
    list(APPEND _points "${_sec}.${_frac}")
endforeach()
list(LENGTH _points _n_points)
message(STATUS "kill points (full run ${_full_ms} ms): ${_points}")
set(_ok_starts 0)
foreach(_t IN LISTS _points)
    execute_process(COMMAND "${WS}" studio auto run ${_common} --stop "{\"revision_cap\":1,\"fresh_samples\":true}" --budget "{\"evaluations\":4}"
        OUTPUT_VARIABLE _ko ERROR_VARIABLE _ke RESULT_VARIABLE _krc WORKING_DIRECTORY "${WORK}" TIMEOUT ${_t})
    if(_krc STREQUAL "0")
        math(EXPR _ok_starts "${_ok_starts} + 1")
    elseif(_krc MATCHES "terminated|timeout")
        math(EXPR _kills "${_kills} + 1")
    elseif(NOT _krc EQUAL 0)
        # A start that ended by itself with an error must name it (a refusal after an earlier kill is allowed, a silent
        # failure is not).
        string(JSON _kcode ERROR_VARIABLE _kerr GET "${_ko}" error code)
        if(_kerr OR _kcode STREQUAL "")
            fail("kill: the start limited to ${_t} s ended with ${_krc} and no named error: ${_ko} ${_ke}")
        endif()
        message(STATUS "kill after ${_t} s: the start was refused with ${_kcode}")
    endif()
    message(STATUS "kill after ${_t} s: result '${_krc}'")
endforeach()
math(EXPR _k "${_restart_run} + 1")
set(_unfinished 0)
set(_found 0)
set(_kept_runs "")
while(_k LESS 40)
    run(lk lkrc studio auto log --project "${_p}" --run ${_k} --json)
    if(NOT lkrc EQUAL 0)
        break()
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
