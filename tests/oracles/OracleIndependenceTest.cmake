# governance.oracle_independence (MG-843, R6-267), CMake script mode. Runs cmake/OracleIndependence.cmake on
#   1. the real oracle list: must pass and contain mg_oracle_metric_family;
#   2. the planted list: must fail naming mg_oracle_planted_link + mg_core, and mg_oracle_planted_include with the
#      product include directory and the product header include;
#   3. an empty list: must fail.
# Inputs: -DCHECK=<OracleIndependence.cmake> -DREAL=<oracles.targets> -DPLANTED=<planted.targets> -DROOT=<source dir>
#         -DWORK=<scratch dir>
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

if(failures)
    string(REPLACE ";" "\n  " f "${failures}")
    message(FATAL_ERROR "oracle independence test failed:\n  ${f}")
endif()
message("oracle independence test: real list clean, ${detected}/3 planted cases detected")
