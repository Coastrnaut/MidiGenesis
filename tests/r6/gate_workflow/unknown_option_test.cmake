# governance.gate_unknown_option (chore gate-unknown-option, lead decision 2026-12-11, PM ask): cmake/gate.cmake
# refuses any -DGATE_* option it does not support, naming the option, before any step runs; every option it lists or
# documents is accepted. Lesson: gate G-R8-1c silently ignored GATE_WAIVER_FILE on a gate.cmake without waiver support.
#
#   cmake -DROOT=<repo> -DWORK=<scratch dir> -P unknown_option_test.cmake
#
# Configure-only: the refusal runs on a private copy of gate.cmake in a temporary git repository (no product tree is
# configured or built); the accepted options run the dry `commands` action, which runs no step and writes nothing.
cmake_minimum_required(VERSION 3.25)
set(ENV{MG_GATE_PRUNE_TEMP} 0)
set(failures 0)
find_program(GIT git REQUIRED)

function(check cond msg)
    cmake_language(EVAL CODE "if(${cond})\n set(_ok ON)\nelse()\n set(_ok OFF)\nendif()")
    if(_ok)
        message("PASS ${msg}")
    else()
        message("FAIL ${msg}")
        math(EXPR f "${failures} + 1")
        set(failures ${f} PARENT_SCOPE)
    endif()
endfunction()

function(git_in dir)
    execute_process(COMMAND "${GIT}" -c user.name=fixture -c user.email=fixture@invalid -c core.autocrlf=false ${ARGN}
                    WORKING_DIRECTORY "${dir}" RESULT_VARIABLE rc OUTPUT_QUIET ERROR_VARIABLE err)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "git ${ARGN} failed: ${err}")
    endif()
endfunction()

file(REMOVE_RECURSE "${WORK}")
set(R "${WORK}/repo")
file(MAKE_DIRECTORY "${R}/cmake")
file(COPY "${ROOT}/cmake/gate.cmake" "${ROOT}/cmake/msvc_flags_guard.cmake" DESTINATION "${R}/cmake")
file(WRITE "${R}/.gitignore" ".claude/worktrees/\n.autonomy/\nbuild/\n")
git_in("${R}" init -q -b main)
git_in("${R}" add -A)
git_in("${R}" commit -q -m c1)

# 1. An unknown option refuses a real run before any step: non-zero exit, the option named, no run folder, no lock.
execute_process(COMMAND "${CMAKE_COMMAND}" -DGATE_ACTION=run -DGATE_FEATURE=MG-997 -DGATE_STEPS=pass-probe
                        -DGATE_FOO=1 -P "${R}/cmake/gate.cmake"
                WORKING_DIRECTORY "${R}" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
string(REGEX REPLACE "[ \t\r\n]+" " " msg "${o}${e}")
check("NOT rc EQUAL 0" "unknown GATE_FOO exits non-zero (exit ${rc})")
string(FIND "${msg}" "unknown option(s) GATE_FOO" pos_name)
check("pos_name GREATER -1" "the refusal names GATE_FOO")
check("NOT EXISTS \"${R}/.autonomy/evidence/MG-997\"" "no run folder written before the refusal")
string(FIND "${msg}" "[gate]" pos_gate)
check("pos_gate EQUAL -1" "refused before the token lock and any step")

# 2. Two unknown options are both named.
execute_process(COMMAND "${CMAKE_COMMAND}" -DGATE_ACTION=commands -DGATE_FOO=1 -DGATE_BAR=x
                        -P "${R}/cmake/gate.cmake"
                WORKING_DIRECTORY "${R}" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
set(out2 "${o}${e}")
check("NOT rc EQUAL 0 AND out2 MATCHES GATE_BAR AND out2 MATCHES GATE_FOO" "both unknown options named")

# 3. Every option in the known list, and every -DGATE_* option documented in gate.cmake and scripts/README.md, is
#    accepted (each alone, empty value, on the dry commands action).
file(READ "${ROOT}/cmake/gate.cmake" gate_text)
string(REGEX MATCH "set\\(_GATE_KNOWN_OPTIONS[^)]*\\)" known_block "${gate_text}")
string(REGEX MATCHALL "GATE_[A-Z0-9_]+" known "${known_block}")
list(REMOVE_ITEM known GATE_KNOWN_OPTIONS)
list(LENGTH known n_known)
check("n_known GREATER 20" "known option list read from gate.cmake (${n_known} options)")
set(documented "")
foreach(f "${ROOT}/cmake/gate.cmake" "${ROOT}/scripts/README.md")
    file(READ "${f}" t)
    string(REGEX MATCHALL "-DGATE_[A-Z0-9_]+" d "${t}")
    foreach(x IN LISTS d)
        string(SUBSTRING "${x}" 2 -1 x)
        list(APPEND documented "${x}")
    endforeach()
endforeach()
list(REMOVE_DUPLICATES documented)
foreach(opt IN LISTS documented)
    check("\"${opt}\" IN_LIST known" "documented option ${opt} is in the known list")
endforeach()
list(APPEND known ${documented})
list(REMOVE_DUPLICATES known)
list(REMOVE_ITEM known GATE_ACTION)
foreach(opt IN LISTS known)
    execute_process(COMMAND "${CMAKE_COMMAND}" -DGATE_ACTION=commands "-D${opt}=" -P "${ROOT}/cmake/gate.cmake"
                    WORKING_DIRECTORY "${WORK}" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
    set(out3 "${o}${e}")
    check("rc EQUAL 0 AND NOT out3 MATCHES refused" "option ${opt} accepted")
endforeach()

if(failures EQUAL 0)
    message("gate_unknown_option: OK")
else()
    message(FATAL_ERROR "gate_unknown_option: ${failures} failure(s)")
endif()
