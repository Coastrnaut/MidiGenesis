# governance.oracle_independence (MG-843, R6-267), CMake script mode. Runs cmake/OracleIndependence.cmake on
#   1. the real oracle list: must pass and contain mg_oracle_metric_family;
#   2. the planted list: must fail naming mg_oracle_planted_link + mg_core, and mg_oracle_planted_include with the
#      product include directory and the product header include;
#   3. an empty list: must fail.
#   MG-1049: the real list must contain mg_oracle_theory; the planted list must report key_estimate.h (strict_theory_header).
#   MG-1148: the real list must contain mg_oracle_ne5; the planted list must report mg_oracle_planted_ne5 linking mg_core
#   and including a product header (NE5' endpoint variant).
#   MG-1047: the real list must contain mg_oracle_stats_methods; the planted list must also report the forbidden header
#   name (strict_header), the shared constant (strict_constant) and the missing PROTOCOL.md (strict_noprotocol).
#   MG-1926: 4. a hand-checked planted value: mg_oracle_metric_family `hand` on tests/oracles/metric_family/hand/
#      planted_song.json must match every value worked out by hand in that file, and a copy with one wrong hand value
#      (range 8 instead of 7) must be reported as a mismatch.
# Inputs: -DCHECK=<OracleIndependence.cmake> -DREAL=<oracles.targets> -DPLANTED=<planted.targets> -DROOT=<source dir>
#         -DWORK=<scratch dir> -DMETRIC_ORACLE=<mg_oracle_metric_family> -DHAND=<planted_song.json>
cmake_minimum_required(VERSION 3.25)

function(run_check list out_rc out_text)
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DLIST=${list}" "-DROOT=${ROOT}" -P "${CHECK}"
        RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 120)
    set(${out_rc} "${rc}" PARENT_SCOPE)
    set(${out_text} "${o}${e}" PARENT_SCOPE)
endfunction()

set(failures "")

# 1. real list
run_check("${REAL}" rc text)
message("--- real list ---\n${text}")
if(NOT rc STREQUAL "0" OR NOT text MATCHES "oracle independence: [1-9][0-9]* targets, 0 defects")
    list(APPEND failures "real oracle list is not clean (exit ${rc})")
endif()
if(EXISTS "${REAL}")
    file(STRINGS "${REAL}" real_targets REGEX "^target=")
else()
    set(real_targets "")
endif()
if(NOT "target=mg_oracle_metric_family" IN_LIST real_targets)
    list(APPEND failures "mg_oracle_metric_family is not registered in ${REAL}")
endif()
# MG-863 (R6-287): the statistics, ranking and small oracles.
if(NOT "target=mg_oracle_stats" IN_LIST real_targets)
    list(APPEND failures "mg_oracle_stats is not registered in ${REAL}")
endif()
# MG-1047 (R8F33): the independent statistics methods oracle.
if(NOT "target=mg_oracle_stats_methods" IN_LIST real_targets)
    list(APPEND failures "mg_oracle_stats_methods is not registered in ${REAL}")
endif()
# MG-1049 (R8F34): the independent theory oracle.
if(NOT "target=mg_oracle_theory" IN_LIST real_targets)
    list(APPEND failures "mg_oracle_theory is not registered in ${REAL}")
endif()
# MG-1148: the independent NE5' endpoint.
if(NOT "target=mg_oracle_ne5" IN_LIST real_targets)
    list(APPEND failures "mg_oracle_ne5 is not registered in ${REAL}")
endif()

# 2. planted list
set(detected 0)
run_check("${PLANTED}" rc text)
message("--- planted list ---\n${text}")
if(rc STREQUAL "0")
    list(APPEND failures "planted list passed (exit 0)")
else()
    if(text MATCHES "oracle independence: mg_oracle_planted_link: links product library mg_core")
        math(EXPR detected "${detected} + 1")
    else()
        list(APPEND failures "planted mg_core link not reported")
    endif()
    if(text MATCHES "oracle independence: mg_oracle_planted_include: uses product include directory"
       AND text MATCHES "oracle independence: mg_oracle_planted_include: source [^\n]* includes product header midigenesis/")
        math(EXPR detected "${detected} + 1")
    else()
        list(APPEND failures "planted product include directory or header not reported")
    endif()
    # MG-1047 rules (a)-(c)
    if(text MATCHES "oracle independence: mg_oracle_planted_header_name: source [^\n]* includes forbidden product header name portable_math.h")
        math(EXPR detected "${detected} + 1")
    else()
        list(APPEND failures "planted forbidden header name not reported")
    endif()
    if(text MATCHES "oracle independence: mg_oracle_planted_constant: source [^\n]* shares constant 1.5707963267948966 with product file [^\n]*portable_math.h")
        math(EXPR detected "${detected} + 1")
    else()
        list(APPEND failures "planted shared constant not reported")
    endif()
    if(text MATCHES "oracle independence: mg_oracle_planted_no_protocol: strict folder [^\n]*strict_noprotocol has no PROTOCOL.md")
        math(EXPR detected "${detected} + 1")
    else()
        list(APPEND failures "planted missing PROTOCOL.md not reported")
    endif()
    # MG-1049: theory header name
    if(text MATCHES "oracle independence: mg_oracle_planted_theory_header: source [^
]* includes forbidden product header name key_estimate.h")
        math(EXPR detected "${detected} + 1")
    else()
        list(APPEND failures "planted theory header name (key_estimate.h) not reported")
    endif()
    # MG-1148: planted NE5' endpoint variant (links mg_core and includes a product header)
    if(text MATCHES "oracle independence: mg_oracle_planted_ne5: links product library mg_core"
       AND text MATCHES "oracle independence: mg_oracle_planted_ne5: source [^\n]* includes product header midigenesis/")
        math(EXPR detected "${detected} + 1")
    else()
        list(APPEND failures "planted NE5' endpoint variant not reported")
    endif()
endif()

# 3. empty list
file(MAKE_DIRECTORY "${WORK}")
file(WRITE "${WORK}/empty.targets" "")
run_check("${WORK}/empty.targets" rc text)
message("--- empty list ---\n${text}")
if(NOT rc STREQUAL "0" AND text MATCHES "empty target list")
    math(EXPR detected "${detected} + 1")
else()
    list(APPEND failures "empty target list not rejected")
endif()

# 4. hand-checked planted value (MG-1926)
set(hand_summary "not run")
if(NOT METRIC_ORACLE OR NOT HAND)
    list(APPEND failures "pass -DMETRIC_ORACLE and -DHAND for the hand-checked planted value")
else()
    execute_process(COMMAND "${METRIC_ORACLE}" hand "${HAND}" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 60)
    string(REGEX MATCHALL "hand [^\n]*" hand_lines "${o}")
    string(REPLACE ";" "\n" hand_text "${hand_lines}")
    message("--- hand-checked planted value ---\n${hand_text}${e}")
    string(REGEX MATCH "hand-checked planted value: ([0-9]+)/([0-9]+)" hand_summary "${o}")
    if(NOT rc STREQUAL "0" OR NOT hand_summary OR NOT CMAKE_MATCH_1 STREQUAL CMAKE_MATCH_2 OR CMAKE_MATCH_2 LESS 1)
        list(APPEND failures "hand-checked planted value does not match (exit ${rc})")
    endif()
    # negative case: the same song with one wrong hand value must be reported
    file(READ "${HAND}" hand_doc)
    string(JSON hand_doc SET "${hand_doc}" expect 0 value 8)
    file(MAKE_DIRECTORY "${WORK}")
    file(WRITE "${WORK}/hand_wrong.json" "${hand_doc}")
    execute_process(COMMAND "${METRIC_ORACLE}" hand "${WORK}/hand_wrong.json" RESULT_VARIABLE rc OUTPUT_VARIABLE o TIMEOUT 60)
    if(NOT rc STREQUAL "1" OR NOT o MATCHES "hand pitch.range_semitones: oracle 7.0, hand 8.0: MISMATCH")
        list(APPEND failures "a wrong hand value was not reported as a mismatch (exit ${rc})")
    endif()
    # a song file that is missing or cut off is exit 2 and named, not a mismatch (1) and not a success
    file(WRITE "${WORK}/hand_cut.json" "{\"expect\": [")
    foreach(unreadable hand_missing hand_cut)
        execute_process(COMMAND "${METRIC_ORACLE}" hand "${WORK}/${unreadable}.json" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 60)
        if(NOT rc STREQUAL "2" OR NOT e MATCHES "${unreadable}")
            list(APPEND failures "${unreadable}.json: exit ${rc}, expected 2 with the file named: ${e}")
        endif()
    endforeach()
endif()

if(failures)
    string(REPLACE ";" "\n  " f "${failures}")
    message(FATAL_ERROR "oracle independence test failed:\n  ${f}")
endif()
message("oracle independence test: real list clean, ${detected}/8 planted cases detected, ${hand_summary}")
