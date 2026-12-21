# backlog.cap_0039.ac03_capture_names_its_attempt (MG-3800): an egress capture is accepted only for the run folder, stage,
# cell and attempt it names. Planted captures and ledgers only; no provider, CLI or network.
#   cmake -DEXE=<mg_evidence> -DWORK=<dir> -P capture_names.cmake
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

# 1: every name is right. The folder may be typed in other ways.
capture(right.json run-a S c1 1 0)
record("${R}" S c1 1 ok right.json OK)
capture(right2.json run-a S c1 2 0)
record("${R}/inner/.." S c1 2 ok right2.json OK)
capture(right3.json run-a S c1 3 0)
record("run-a/" S c1 3 ok right3.json OK)

# 2: exactly one name differs; the message names it and shows both values.
capture(run.json run-b S c2 1 0)
record("${R}" S c2 1 ok run.json capture_mismatch "run folder" "run-b" "run-a")
capture(stage.json run-a T c2 1 0)
record("${R}" S c2 1 ok stage.json capture_mismatch "observed stage" "T" "S")
capture(cell.json run-a S c9 1 0)
record("${R}" S c2 1 ok cell.json capture_mismatch "observed cell" "c9" "c2")
capture(attempt.json run-a S c2 7 0)
record("${R}" S c2 1 ok attempt.json capture_mismatch "observed attempt" "7" "1")
# upper and lower case count; of two differences the first one is named
capture(case.json run-a s c2 1 0)
record("${R}" S c2 1 ok case.json capture_mismatch "observed stage")
capture(two.json run-a T c9 1 0)
record("${R}" S c2 1 ok two.json capture_mismatch "observed stage")

# Network use is reported before another name.
capture(busy.json run-b S c2 1 3)
record("${R}" S c2 1 ok busy.json egress_observed)

# 3: the earlier version, and a name that is missing, empty or of the wrong kind.
set(zero "\"transport_attempts\":0,\"network_objects\":0,\"host_lookups\":0}\n")
file(WRITE "${WORK}/v1.json" "{\"schema\":\"mg.evidence.egress_capture/1\",${zero}")
record("${R}" S c2 1 ok v1.json capture "names no attempt")
set(v2 "{\"schema\":\"mg.evidence.egress_capture/2\"")
file(WRITE "${WORK}/norun.json" "${v2},\"stage\":\"S\",\"cell\":\"c2\",\"attempt\":1,${zero}")
file(WRITE "${WORK}/nostage.json" "${v2},\"run\":\"run-a\",\"cell\":\"c2\",\"attempt\":1,${zero}")
file(WRITE "${WORK}/emptycell.json" "${v2},\"run\":\"run-a\",\"stage\":\"S\",\"cell\":\"\",\"attempt\":1,${zero}")
file(WRITE "${WORK}/textattempt.json" "${v2},\"run\":\"run-a\",\"stage\":\"S\",\"cell\":\"c2\",\"attempt\":\"1\",${zero}")
file(WRITE "${WORK}/attempt0.json" "${v2},\"run\":\"run-a\",\"stage\":\"S\",\"cell\":\"c2\",\"attempt\":0,${zero}")
foreach(f IN ITEMS norun nostage emptycell textattempt attempt0)
    record("${R}" S c2 1 ok ${f}.json capture)
endforeach()

# 4: a ledger written before this feature lists as before.
string(REPEAT "a" 64 old)
set(line "{\"schema\":\"mg.evidence.attempt/1\",\"stage\":\"S\",\"cell\":\"c\",\"attempt\":1,\"status\":\"ok\",\"backend\":\"none\",\"note\":\"\",\"utc\":\"${NOW}\",\"network\":\"observed_none\",\"capture_sha256\":\"${old}\"}\n")
file(WRITE "${WORK}/old/attempts-ledger.jsonl" "${line}")
execute_process(COMMAND "${EXE}" attempt-ledger list --run-dir "${WORK}/old" --json RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
if(NOT rc STREQUAL "0" OR NOT o MATCHES "${old}")
    list(APPEND failures "old ledger: exit ${rc}: ${o}${e}")
endif()

if(failures)
    list(JOIN failures "\n  " msg)
    message(FATAL_ERROR "capture names:\n  ${msg}")
endif()
message(STATUS "capture names: OK")
