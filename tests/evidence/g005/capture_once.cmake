# backlog.cap_0039.ac04_capture_used_once (MG-3800): an egress capture that already backs an attempt is refused for every
# other attempt of the ledger, whatever it names. Planted captures and ledgers only; no provider, CLI or network.
#   cmake -DEXE=<mg_evidence> -DWORK=<dir> -P capture_once.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${WORK}")
set(failures "")
set(NOW "2026-12-21T10:00:00Z")
set(R "${WORK}/run-a")
set(L "${R}/attempts-ledger.jsonl")
file(MAKE_DIRECTORY "${R}/inner")

# Writes a capture that saw nothing; `seen` transport attempts otherwise.
function(capture file run stage cell attempt seen)
    file(WRITE "${WORK}/${file}" "{\"schema\":\"mg.evidence.egress_capture/2\",\"run\":\"${run}\",\"stage\":\"${stage}\",\"cell\":\"${cell}\",\"attempt\":${attempt},\"transport_attempts\":${seen},\"network_objects\":0,\"host_lookups\":0}\n")
endfunction()
# Records one event with a capture and compares the result: `want` is OK or the refusal code. After a refusal the ledger
# file must be the same bytes; the words in ARGN must be in the output.
macro(record dir stage cell attempt status file want)
    set(before "")
    if(EXISTS "${L}")
        file(READ "${L}" before)
    endif()
    execute_process(COMMAND "${EXE}" attempt-ledger append --run-dir "${dir}" --stage "${stage}" --cell "${cell}" --attempt ${attempt}
                            --status ${status} --network none --egress-capture "${WORK}/${file}" --now "${NOW}" --json
                    WORKING_DIRECTORY "${WORK}" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 120)
    set(text "${o}${e}")
    set(after "")
    if(EXISTS "${L}")
        file(READ "${L}" after)
    endif()
    set(what "${dir} ${stage}/${cell}/${attempt} ${status} with ${file}")
    if("${want}" STREQUAL "OK")
        file(SHA256 "${WORK}/${file}" sha)
        if(NOT rc STREQUAL "0" OR NOT after MATCHES "\"observed_none\",\"capture_sha256\":\"${sha}\"}\n$")
            list(APPEND failures "${what}: exit ${rc}, not recorded as observed: ${text}")
        endif()
    else()
        if(NOT rc STREQUAL "7" OR NOT text MATCHES "evidence\\.attempt_ledger\\.${want}\"")
            list(APPEND failures "${what}: exit ${rc}, wanted ${want}: ${text}")
        endif()
        if(NOT after STREQUAL before)
            list(APPEND failures "${what}: the refusal changed the ledger")
        endif()
        set(words "${ARGN}")
        foreach(word IN LISTS words)
            string(FIND "${text}" "${word}" at)
            if(at EQUAL -1)
                list(APPEND failures "${what}: the message lacks '${word}': ${text}")
            endif()
        endforeach()
    endif()
endmacro()

# 1: the capture of attempt 1 is given again for another attempt, another cell and another stage.
capture(one.json run-a S c1 1 0)
record("${R}" S c1 1 started one.json OK)
record("${R}" S c1 2 ok one.json capture_used "stage S cell c1 attempt 1")
record("${R}" S c2 1 ok one.json capture_used "stage S cell c1 attempt 1")
record("${R}" T c1 1 ok one.json capture_used "stage S cell c1 attempt 1")

# 3: another event of the same attempt may use it.
record("${R}" S c1 1 ok one.json OK)

# 2: another attempt already holds the hash of a capture that names the attempt being recorded.
capture(taken.json run-a S c5 1 0)
file(SHA256 "${WORK}/taken.json" sha)
file(APPEND "${L}" "{\"schema\":\"mg.evidence.attempt/1\",\"stage\":\"S\",\"cell\":\"c4\",\"attempt\":1,\"status\":\"ok\",\"backend\":\"none\",\"note\":\"\",\"utc\":\"${NOW}\",\"network\":\"observed_none\",\"capture_sha256\":\"${sha}\"}\n")
record("${R}" S c5 1 ok taken.json capture_used "stage S cell c4 attempt 1")

# A capture of its own is accepted.
capture(own.json run-a S c6 1 0)
record("${R}" S c6 1 ok own.json OK)

if(failures)
    list(JOIN failures "\n  " msg)
    message(FATAL_ERROR "capture used once:\n  ${msg}")
endif()
message(STATUS "capture used once: OK")
