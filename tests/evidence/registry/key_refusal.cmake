# MG-908 FR-008 and SC-004, MG-956 FR-008: a word that looks like a key is refused before anything else. evidence.r7_transcript
# asks for the same at its end, but it needs Python and stays outside the gate; this check needs neither Python nor a studio
# program. The person gets exit 5, the refusal's code and the position of the word. The word itself is shown nowhere, and
# nothing is written. `mg_evidence op` is handed on before the common check and refuses for itself, so it has a case of its own.
# `cmake -P` with -DEXE=<mg_evidence> and -DWORK=<own folder>. Every key here is made up.
cmake_minimum_required(VERSION 3.25)
foreach(v EXE WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "key_refusal: -D${v} is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/sessions/base")
file(WRITE "${WORK}/sessions/base/transcript.jsonl" "{}\n")
set(failures "")

function(state out)
    file(GLOB_RECURSE found LIST_DIRECTORIES true "${WORK}/*")
    file(SHA256 "${WORK}/sessions/base/transcript.jsonl" sha)
    set(${out} "${found};${sha}" PARENT_SCOPE)
endfunction()
state(before)

# The key prefixes are joined at run time, so the repository's secret scan never sees a key-shaped literal.
set(sk "sk-ant-")
set(ak "AKIA")
set(plain "evidence.validation.secret_like")
# <code>|<position the person is told>|<words>. mg_evidence counts its words from 1; `op` counts the words after itself.
foreach(case "${plain}|6|registry|write|--root|${WORK}/sroot|--api-key|FAKE-value"
             "${plain}|8|transcript|verify|--session|base|--sessions|${WORK}/sessions|--note|${sk}FAKE-value00"
             "${plain}|6|registry|check|--root|${WORK}|--token|FAKE-value"
             "${plain}|4|canon|--form|pretty|Bearer FAKE-value"
             "${plain}|6|registry|write|--root|${WORK}/sroot|--x|${ak}FAKEVALUE0000000"
             "op.validation.secret_like|7|op|studio|--session|new|--sessions|${WORK}/opsessions|--token|FAKE-value")
    string(REPLACE "|" ";" args "${case}")
    list(POP_FRONT args want position)
    set(json --json)
    if(want MATCHES "^op")
        set(json "")  # `op` always answers in JSON
    endif()
    execute_process(COMMAND "${EXE}" ${args} ${json} WORKING_DIRECTORY "${WORK}" TIMEOUT 60
                    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    list(SUBLIST args 0 2 name)
    string(JSON code ERROR_VARIABLE e GET "${out}" error code)
    string(JSON text ERROR_VARIABLE e GET "${out}" error message)
    if(NOT rc EQUAL 5 OR NOT code STREQUAL want)
        list(APPEND failures "${name}: exit ${rc}, code ${code}, wanted exit 5 and ${want}")
    endif()
    if(NOT text MATCHES "^argument ${position} looks like a credential")
        list(APPEND failures "${name}: the message does not name word ${position}")
    endif()
    if("${out}${err}" MATCHES "FAKE")
        list(APPEND failures "${name}: the key-like word is shown")
    endif()
    state(after)
    if(NOT after STREQUAL before)
        list(APPEND failures "${name}: the refused command wrote something")
    endif()
endforeach()

# The same command without the key-like word is not refused as one.
execute_process(COMMAND "${EXE}" registry check --root "${WORK}" --json WORKING_DIRECTORY "${WORK}" TIMEOUT 60
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if("${out}${err}" MATCHES "secret_like" OR "${out}" STREQUAL "")
    list(APPEND failures "a command without a key-like word is refused as one, or gives no answer (exit ${rc})")
endif()

if(failures)
    list(JOIN failures "\n  " shown)
    message(FATAL_ERROR "key_refusal:\n  ${shown}")
endif()
message(STATUS "key_refusal: OK (six refusals, one control)")
