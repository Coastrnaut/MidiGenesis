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

# 7. A file name in the queue folder that is no ticket is skipped: the line goes on, and the caller names the file once,
# also when it looks several times.
_new_case(unknown_name_skipped)
file(TOUCH "${_dir}/queue/damaged.ticket")
_run(folder-a 0 ${_try} ${_ok})
_plant(build-1-1 -60 0 w)
_run(folder-a 2 ${_try} ${_ok})
string(REGEX MATCHALL "not a ticket name, skipped: [^\n]*damaged.ticket" _named "${_out}")
list(LENGTH _named _n)
_log_lines(_l)
if(NOT _n EQUAL 1 OR _l MATCHES "no-queue")
    _fail("expected the file named once and no no-queue line, got ${_n} and <${_l}>")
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

# 11. A waiting caller is killed. The next call from its folder sees at once that it is gone and has its place: before a
# caller that came later, without the 120 s of case 9. While the lock beside the ticket is held, the caller counts as
# alive and nobody takes its place.
_new_case(place_kept_after_kill)
_plant(build-1-1 -60 0 w)
file(GLOB _earlier "${_dir}/queue/*.ticket")
function(_kill_a_waiting_caller)
    execute_process(COMMAND ${_wait} ${_ok} WORKING_DIRECTORY "${WORK}/folder-a" TIMEOUT 10 RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET)
    file(GLOB lock "${_dir}/queue/*.lock")
    list(LENGTH lock n)
    if(rc MATCHES "^[0-9]+$" OR NOT n EQUAL 1)
        _fail("expected a killed caller and its lock file, got <${rc}> and <${lock}>")
    endif()
    set(_lock "${lock}" PARENT_SCOPE)
endfunction()
_kill_a_waiting_caller()
file(REMOVE "${_earlier}")
_plant(build-1-1 2 0 w)
file(LOCK "${_lock}" GUARD PROCESS TIMEOUT 5)
_run(folder-a 2 ${_try} ${_ok})
file(LOCK "${_lock}" RELEASE)
_run(folder-b 2 ${_try} ${_ok})
_run(folder-a 0 ${_try} ${_ok})
if(EXISTS "${_lock}")
    _fail("the lock file of the killed caller is still there")
endif()
_passed()

# 12. The same without a lock file, as an older copy of the wrapper leaves it: the ticket counts for the 120 s.
_new_case(killed_without_lock_file)
_plant(build-1-1 -60 0 w)
_kill_a_waiting_caller()
file(REMOVE "${_lock}")
file(GLOB _tickets "${_dir}/queue/*_w_00000000000000000000000000000000_*.ticket")
file(REMOVE ${_tickets})
_run(folder-a 2 ${_try} ${_ok})
_passed()

# 13. Another program has a waiting caller's ticket open for several looks, so it cannot be renamed (Windows; elsewhere
# the rename works). The caller stays in line, keeps its place and gets the token afterwards.
_new_case(ticket_open_elsewhere)
file(WRITE "${WORK}/block.cmake" [=[
foreach(i RANGE 240)
    file(GLOB ticket "${QUEUE}/*_w_*.ticket")
    if(NOT ticket STREQUAL "")
        break()
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 0.5)
endforeach()
file(LOCK "${ticket}" GUARD PROCESS TIMEOUT 5)
execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 25)
if(CMAKE_HOST_WIN32 AND NOT EXISTS "${ticket}")
    message(FATAL_ERROR "the ticket was renamed although it was open")
endif()
]=])
execute_process(COMMAND "${CMAKE_COMMAND}" "-DDIR=${_dir}" "-DWRAP=${_wrap}" -P "${WORK}/second.cmake"
                COMMAND ${_wait} "${CMAKE_COMMAND}" "-DQUEUE=${_dir}/queue" -P "${WORK}/block.cmake"
                RESULTS_VARIABLE _rcs OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
string(APPEND _out "${_err}")
file(GLOB _left "${_dir}/queue/*")
_log_lines(_l)
if(NOT _rcs STREQUAL "0;0" OR NOT _left STREQUAL "" OR _l MATCHES "no-queue")
    _fail("expected exits 0;0, an empty queue folder and no no-queue line, got <${_rcs}> and <${_l}>")
endif()
_passed()

# 14. An older copy of the wrapper beside this one. It knows no line, as this copy with the line switched off. It can take
# a free token out of turn, but it leaves nothing in the line, so the caller behind it gets the token as soon as it ends.
_new_case(older_copy_beside)
file(READ "${_wrap}" _text)
string(REPLACE "set(_queue_on TRUE)" "set(_queue_on FALSE)" _old_text "${_text}")
if(_old_text STREQUAL _text)
    _fail("the switch of the waiting line was not found in the wrapper")
endif()
file(COPY "${ROOT}/cmake/" DESTINATION "${WORK}/old" FILES_MATCHING PATTERN "*.cmake")
file(WRITE "${WORK}/old/build_token.cmake" "${_old_text}")
set(_old ${_one} -P "${WORK}/old/build_token.cmake" --)
_plant(build-1-1 -60 0 w)
_run(folder-b 0 ${_old} ${_ok})
file(GLOB _tickets "${_dir}/queue/*")
file(REMOVE ${_tickets})
execute_process(COMMAND "${CMAKE_COMMAND}" "-DDIR=${_dir}" "-DWRAP=${_wrap}" -P "${WORK}/second.cmake"
                COMMAND ${_old} "${CMAKE_COMMAND}" "-DQUEUE=${_dir}/queue" -P "${WORK}/watch.cmake"
                RESULTS_VARIABLE _rcs OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
string(APPEND _out "${_err}")
file(GLOB _left "${_dir}/queue/*")
if(NOT _rcs STREQUAL "0;0" OR NOT _left STREQUAL "")
    _fail("expected exits 0;0 and an empty queue folder, got <${_rcs}>")
endif()
_passed()

message(STATUS "build token queue: OK (${_ran} cases)")
