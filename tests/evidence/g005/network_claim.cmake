# backlog.cap_0039.ac01_back_no_network_claim_egress_capture (MG-1325): a no-network claim in the attempt ledger is
# labelled by the tool from an egress capture: observed_none with the capture's SHA-256 when every counter is 0,
# declared_none without a capture; a capture showing egress refuses the claim, a bare "none" line is a damaged ledger, and
# a line without a claim keeps its earlier bytes. Planted files only; no provider, CLI or network.
#   cmake -DEXE=<mg_evidence> -DWORK=<dir> -P network_claim.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(failures "")
set(NOW "2026-12-20T10:00:00Z")

function(ev)
    execute_process(COMMAND "${EXE}" ${ARGN} --json RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 120)
    string(REPLACE "\r" "" t "${o}${e}")
    set(rc "${rc}" PARENT_SCOPE)
    set(text "${t}" PARENT_SCOPE)
endfunction()
macro(fail msg)
    list(APPEND failures "${msg}")
endmacro()
function(capture file cell t n h)
    file(WRITE "${file}" "{\"schema\":\"mg.evidence.egress_capture/2\",\"run\":\"run\",\"stage\":\"S\",\"cell\":\"${cell}\",\"attempt\":1,\"transport_attempts\":${t},\"network_objects\":${n},\"host_lookups\":${h}}\n")
endfunction()

set(R "${WORK}/run")
file(MAKE_DIRECTORY "${R}")
set(L "${R}/attempts-ledger.jsonl")

# 5: no claim -> the line has exactly the earlier fields.
ev(attempt-ledger append --run-dir "${R}" --stage S --cell c0 --attempt 1 --status ok --now "${NOW}")
file(READ "${L}" l0)
if(NOT rc STREQUAL "0" OR NOT l0 STREQUAL "{\"schema\":\"mg.evidence.attempt/1\",\"stage\":\"S\",\"cell\":\"c0\",\"attempt\":1,\"status\":\"ok\",\"backend\":\"none\",\"note\":\"\",\"utc\":\"${NOW}\"}\n")
    fail("no claim: line changed: ${l0}")
endif()

# 1: capture with every counter 0 -> observed_none and the capture's hash.
capture("${WORK}/zero.json" c1 0 0 0)
file(SHA256 "${WORK}/zero.json" zsha)
ev(attempt-ledger append --run-dir "${R}" --stage S --cell c1 --attempt 1 --status ok --network none --egress-capture "${WORK}/zero.json" --now "${NOW}")
file(READ "${L}" l1)
if(NOT rc STREQUAL "0" OR NOT l1 MATCHES "\"cell\":\"c1\"[^\n]*\"network\":\"observed_none\",\"capture_sha256\":\"${zsha}\"}")
    fail("observed: exit ${rc}: ${l1} ${text}")
endif()

# 2: no capture -> declared_none, no hash.
ev(attempt-ledger append --run-dir "${R}" --stage S --cell c2 --attempt 1 --status ok --network none --now "${NOW}")
file(READ "${L}" l2)
if(NOT rc STREQUAL "0" OR NOT l2 MATCHES "\"cell\":\"c2\"[^\n]*\"network\":\"declared_none\"}\n$")
    fail("declared: exit ${rc}: ${l2}")
endif()

# 3: a capture showing one transport attempt refuses the claim; nothing is written.
capture("${WORK}/seen.json" c3 1 0 0)
ev(attempt-ledger append --run-dir "${R}" --stage S --cell c3 --attempt 1 --status ok --network none --egress-capture "${WORK}/seen.json" --now "${NOW}")
file(READ "${L}" l3)
if(rc STREQUAL "0" OR NOT text MATCHES "evidence.attempt_ledger.egress_observed" OR NOT l3 STREQUAL l2)
    fail("egress seen: exit ${rc}: ${text}")
endif()
# a malformed capture refuses too
file(WRITE "${WORK}/bad.json" "{\"schema\":\"mg.evidence.egress_capture/2\",\"run\":\"run\",\"stage\":\"S\",\"cell\":\"c3\",\"attempt\":1,\"transport_attempts\":0}\n")
ev(attempt-ledger append --run-dir "${R}" --stage S --cell c3 --attempt 1 --status ok --network none --egress-capture "${WORK}/bad.json" --now "${NOW}")
if(rc STREQUAL "0" OR NOT text MATCHES "evidence.attempt_ledger.capture")
    fail("malformed capture: exit ${rc}: ${text}")
endif()
# the same counters without the schema id, and a missing file, refuse too
file(WRITE "${WORK}/noschema.json" "{\"transport_attempts\":0,\"network_objects\":0,\"host_lookups\":0}\n")
foreach(c IN ITEMS noschema.json missing.json)
    ev(attempt-ledger append --run-dir "${R}" --stage S --cell c3 --attempt 1 --status ok --network none --egress-capture "${WORK}/${c}" --now "${NOW}")
    if(NOT rc STREQUAL "7" OR NOT text MATCHES "evidence.attempt_ledger.capture")
        fail("capture ${c}: exit ${rc}: ${text}")
    endif()
endforeach()
# a capture without the claim is a usage error
ev(attempt-ledger append --run-dir "${R}" --stage S --cell c3 --attempt 1 --status ok --egress-capture "${WORK}/zero.json" --now "${NOW}")
if(NOT rc STREQUAL "2")
    fail("capture without a claim: exit ${rc}: ${text}")
endif()
# the operator cannot choose a label
ev(attempt-ledger append --run-dir "${R}" --stage S --cell c3 --attempt 1 --status ok --network observed_none --now "${NOW}")
if(NOT rc STREQUAL "2")
    fail("operator label: exit ${rc}: ${text}")
endif()
ev(attempt-ledger list --run-dir "${R}")
string(JSON cnt GET "${text}" result count)
if(NOT cnt STREQUAL "3")
    fail("list after refusals: ${cnt}")
endif()

# 4: a bare "none" (or an observed claim without a hash) is a damaged ledger.
set(D "${WORK}/damaged")
file(MAKE_DIRECTORY "${D}")
foreach(bad IN ITEMS "\"network\":\"none\"" "\"network\":\"observed_none\"" "\"network\":\"declared_none\",\"capture_sha256\":\"${zsha}\""
        "\"capture_sha256\":\"${zsha}\"")
    file(WRITE "${D}/attempts-ledger.jsonl"
         "{\"schema\":\"mg.evidence.attempt/1\",\"stage\":\"S\",\"cell\":\"c\",\"attempt\":1,\"status\":\"ok\",\"backend\":\"none\",\"note\":\"\",\"utc\":\"${NOW}\",${bad}}\n")
    ev(attempt-ledger list --run-dir "${D}")
    if(rc STREQUAL "0" OR NOT text MATCHES "evidence.attempt_ledger.damaged")
        fail("damaged ${bad}: exit ${rc}: ${text}")
    endif()
endforeach()

if(failures)
    list(JOIN failures "\n  " msg)
    message(FATAL_ERROR "network claim:\n  ${msg}")
endif()
message(STATUS "network claim: OK")
