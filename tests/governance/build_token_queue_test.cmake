# governance.build_token_queue: the waiting line of the build token wrapper (MG-4906, cmake/build_token.cmake).
# Inputs: ROOT (source dir), WORK (scratch dir), RUNNER (this build's mg_job_run; Windows). Every case has its own token
# folder below WORK, so the real tokens are never touched. Most cases plant the ticket of an imagined other caller and
# look at what the wrapper does; the last ones use two real callers.
cmake_minimum_required(VERSION 3.29)
if(DEFINED RUNNER AND NOT RUNNER STREQUAL "")
    set(ENV{MG_JOB_RUNNER} "${RUNNER}")
endif()
set(ENV{MG_JOB_RUN_SCCACHE} 0)  # never start or touch the shared compiler cache server
set(_wrap "${ROOT}/cmake/build_token.cmake")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/folder-a" "${WORK}/folder-b")
set(_ok "${CMAKE_COMMAND}" -E true)
set(_ran 0)

# A new token folder for the next case. GATE_SLOTS equals SLOTS, so no gate probe runs.
macro(_new_case name)
    set(_name "${name}")
    set(_dir "${WORK}/${name}")
    file(MAKE_DIRECTORY "${_dir}/queue")
    set(_one "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DSLOTS=1 -DGATE_SLOTS=1)
    set(_try ${_one} -DMODE=try -P "${_wrap}" --)
    set(_wait ${_one} -P "${_wrap}" --)
endmacro()
function(_fail text)
    file(GLOB tickets RELATIVE "${_dir}/queue" "${_dir}/queue/*")
    message(FATAL_ERROR "build_token_queue case '${_name}': ${text}\ntickets: ${tickets}\n${_out}")
endfunction()
# Runs a command in FOLDER and checks its exit code; the output stays in _out.
function(_run folder expect)
    execute_process(COMMAND ${ARGN} WORKING_DIRECTORY "${WORK}/${folder}" RESULT_VARIABLE rc OUTPUT_VARIABLE _out ERROR_VARIABLE err)
    string(APPEND _out "${err}")
    if(NOT rc STREQUAL "${expect}")
        _fail("expected exit ${expect}, got ${rc}")
    endif()
    set(_out "${_out}" PARENT_SCOPE)
endfunction()
# Plants a ticket: LINE (pool and limits), when its caller started and when it last showed life (seconds from now), STATE.
function(_plant line started alive state)
    string(TIMESTAMP now "%s" UTC)
    math(EXPR started "${now} + (${started})")
    math(EXPR alive "${now} + (${alive})")
    string(RANDOM LENGTH 12 ALPHABET 0123456789abcdef id)
    file(TOUCH "${_dir}/queue/${line}_${started}000000_${alive}_${state}_00000000000000000000000000000000_${id}.ticket")
endfunction()
function(_log_lines out)
    set(lines "")
    if(EXISTS "${_dir}/waits.log")
        file(STRINGS "${_dir}/waits.log" lines)
    endif()
    set(${out} "${lines}" PARENT_SCOPE)
endfunction()
macro(_passed)
    math(EXPR _ran "${_ran} + 1")
    message(STATUS "build_token_queue case '${_name}': OK")
endmacro()

# 1. The token is free, but an earlier caller is waiting: a later one does not take it, and says why.
_new_case(earlier_caller_first)
_plant(build-1-1 -60 0 w)
_run(folder-a 2 ${_try} ${_ok})
if(NOT _out MATCHES "1 in line before this one")
    _fail("the message does not name the line")
endif()
_passed()

# 2. None of these holds anyone up: a caller that left, one without a sign of life for more than 120 s, a time in the
# future, another pool, and other limits.
_new_case(others_do_not_block)
_plant(build-1-1 -60 0 l)
_plant(build-1-1 -900 -200 w)
_plant(build-1-1 -60 500 w)
_plant(test-1-1 -60 0 w)
_plant(build-6-4 -60 0 w)
_run(folder-a 0 ${_try} ${_ok})
_passed()

# 3. A ticket older than 10 minutes is deleted; a younger one stays.
_new_case(old_ticket_deleted)
_plant(build-1-1 -2000 -1000 w)
_plant(build-1-1 -400 -300 w)
_run(folder-a 0 ${_try} ${_ok})
file(GLOB _left "${_dir}/queue/*.ticket")
list(LENGTH _left _n)
if(NOT _n EQUAL 1)
    _fail("expected one ticket to stay, got ${_n}")
endif()
_passed()

# 4. A caller that found the token taken gets its place back when it calls again from the same folder, before a caller
# that came after it. A call from another folder has no such place.
_new_case(place_kept)
_run(folder-a 2 ${_wait} ${_try} ${_ok})
_plant(build-1-1 2 0 w)
_run(folder-b 2 ${_try} ${_ok})
_run(folder-a 0 ${_try} ${_ok})
_run(folder-a 2 ${_try} ${_ok})  # the place was used: this call is a new one
_passed()

# 5. The same after a wait-mode caller gave up with exit 3.
_new_case(place_kept_after_timeout)
_run(folder-a 3 ${_wait} ${_one} -DMAX_WAIT=0 -P "${_wrap}" -- ${_ok})
_plant(build-1-1 2 0 w)
_run(folder-a 0 ${_try} ${_ok})
_passed()

# 6. The reserved critical-path token does not go through the line; a shared token does.
_new_case(reserved_token_exempt)
file(WRITE "${_dir}/critical.owner" "${WORK}/folder-a\n")
_plant(build-2-2 -60 0 w)
set(_two "${CMAKE_COMMAND}" -DTOKEN_DIR=${_dir} -DSLOTS=2 -DGATE_SLOTS=2 -DMODE=try -P "${_wrap}" --)
_run(folder-a 0 ${_two} ${_ok})
_run(folder-b 2 ${_two} ${_ok})
_passed()

# 7. A file name in the queue folder that is no ticket: the caller goes on as before the line existed, although an
# earlier caller is waiting, and the reason stands in waits.log.
_new_case(unreadable_ticket)
_plant(build-1-1 -60 0 w)
file(TOUCH "${_dir}/queue/damaged.ticket")
_run(folder-a 0 ${_try} ${_ok})
_log_lines(_l)
if(NOT _l MATCHES "\tno-queue\t[^\t]+\tnot a ticket name: damaged.ticket$")
    _fail("expected a no-queue line in waits.log, got <${_l}>")
endif()
_passed()

# 8. No queue folder can be made (a file has its name): a caller still gives up after MAX_WAIT, and a free token is taken.
_new_case(no_queue_folder)
file(REMOVE_RECURSE "${_dir}/queue")
file(WRITE "${_dir}/queue" "in the way")
_run(folder-a 3 ${_wait} ${_one} -DMAX_WAIT=0 -P "${_wrap}" -- ${_ok})
_log_lines(_l)
if(NOT _l MATCHES "\tno-queue\t[^\t]+\tno ticket can be written in ")
    _fail("expected a no-queue line in waits.log, got <${_l}>")
endif()
_run(folder-a 0 ${_try} ${_ok})
_passed()

# 9. A killed caller's ticket holds the line only until it has shown no life for 120 s: planted at 80 s, so the caller
# behind it waits a few looks and then gets the token.
_new_case(killed_caller_skipped)
_plant(build-1-1 -300 -80 w)
_run(folder-a 0 ${_one} -DMAX_WAIT=300 -P "${_wrap}" -- ${_ok})
_log_lines(_l)
if(NOT _l MATCHES "\ttaken\t[^\t]+\tearlier callers are waiting for a token [(]1 in line before this one[)]$")
    _fail("expected one taken line that names the line, got <${_l}>")
endif()
_passed()

# 10. A real waiting caller renews its ticket while it waits and removes it when it gets the token. The holder's command
# watches the queue folder: it ends when the ticket of one caller has shown life twice.
_new_case(ticket_renewed)
file(WRITE "${WORK}/watch.cmake" [=[
set(first "")
foreach(i RANGE 240)
    file(GLOB names RELATIVE "${QUEUE}" "${QUEUE}/*_w_*.ticket")
    if(names MATCHES "^build-1-1_([0-9]+)_([0-9]+)_w_")
        if(first STREQUAL "")
            set(first "${CMAKE_MATCH_1}")
            set(alive "${CMAKE_MATCH_2}")
        elseif(CMAKE_MATCH_1 STREQUAL first AND CMAKE_MATCH_2 GREATER alive)
            return()
        endif()
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 1)
endforeach()
message(FATAL_ERROR "no ticket was renewed: <${names}>")
]=])
# The second caller starts when the first one holds the token. Neither writes into the pipe between them.
file(WRITE "${WORK}/second.cmake" [=[
foreach(i RANGE 240)
    if(EXISTS "${DIR}/token-1.owner")
        break()
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 0.5)
endforeach()
execute_process(COMMAND "${CMAKE_COMMAND}" -DTOKEN_DIR=${DIR} -DSLOTS=1 -DGATE_SLOTS=1 -DMAX_WAIT=300 -P "${WRAP}" --
                "${CMAKE_COMMAND}" -E true OUTPUT_QUIET RESULT_VARIABLE rc)
if(NOT rc STREQUAL "0")
    message(FATAL_ERROR "the second caller ended with ${rc}")
endif()
]=])
execute_process(COMMAND "${CMAKE_COMMAND}" "-DDIR=${_dir}" "-DWRAP=${_wrap}" -P "${WORK}/second.cmake"
                COMMAND ${_wait} "${CMAKE_COMMAND}" "-DQUEUE=${_dir}/queue" -P "${WORK}/watch.cmake"
                RESULTS_VARIABLE _rcs OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
string(APPEND _out "${_err}")
file(GLOB _left "${_dir}/queue/*.ticket")
if(NOT _rcs STREQUAL "0;0" OR NOT _left STREQUAL "")
    _fail("expected exits 0;0 and no ticket left, got <${_rcs}>")
endif()
_passed()

message(STATUS "build token queue: OK (${_ran} cases)")
