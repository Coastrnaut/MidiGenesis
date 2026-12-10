# governance.r8_retirement_tl009 (MG-1087, plan scope "TL-009"): the helper tests/r6/process/retired_names.cmake returns
# exactly the names recorded as retired or relabelled (old name) in a mg.r8.retirement/1 table, the TL-009 rule drops
# only those from its lost-name list, an unrecorded removal is still reported, and a malformed table stops the run.
# Planted tables under WORK only.
#   -DROOT=<repository> -DWORK=<scratch dir>
cmake_minimum_required(VERSION 3.28)
foreach(v ROOT WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "retirement_tl009.cmake: -D${v} is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
include("${ROOT}/tests/r6/process/retired_names.cmake")
set(_cases 0)
set(_failures 0)
macro(_t name)
    math(EXPR _cases "${_cases} + 1")
    if(${ARGN})
        message(STATUS "ok   ${name}")
    else()
        math(EXPR _failures "${_failures} + 1")
        message(STATUS "FAIL ${name}")
    endif()
endmacro()

# the TL-009 rule as test_lists_per_area.cmake applies it
set(SNAPSHOT governance.kept governance.retired_one governance.old_name governance.lost)
set(LISTED governance.kept governance.new_name)
file(WRITE "${WORK}/table.json" [=[{
  "schema": "mg.r8.retirement/1",
  "retired": [{"test": "governance.retired_one"}],
  "relabels": [{"from": "governance.old_name", "to": "governance.new_name"}]
}
]=])
mg_retired_names("${WORK}/table.json" _recorded)
message(STATUS "recorded names: ${_recorded}")
string(JOIN "," _got ${_recorded})
_t("recorded names are the retired test and the relabel from" _got STREQUAL "governance.retired_one,governance.old_name")
set(_missing ${SNAPSHOT})
list(REMOVE_ITEM _missing ${LISTED})
list(REMOVE_ITEM _missing ${_recorded})
string(JOIN "," _got ${_missing})
_t("only the unrecorded removal stays missing (TL-009 still fails for it)" _got STREQUAL "governance.lost")

file(WRITE "${WORK}/empty.json" "{\"schema\": \"mg.r8.retirement/1\", \"retired\": [], \"relabels\": []}\n")
mg_retired_names("${WORK}/empty.json" _none)
_t("empty table drops nothing" "x${_none}" STREQUAL "x")
mg_retired_names("${ROOT}/tests/governance/retirement.json" _real)
_t("the committed table records no name (no real retirement before X06)" "x${_real}" STREQUAL "x")

# malformed tables stop the run (a child cmake -P must fail)
set(_probe "${WORK}/probe.cmake")
file(WRITE "${_probe}" "include(\"${ROOT}/tests/r6/process/retired_names.cmake\")\nmg_retired_names(\"\${T}\" x)\n")
foreach(_bad schema missing_list missing_name absent)
    set(_f "${WORK}/${_bad}.json")
    if(_bad STREQUAL "schema")
        file(WRITE "${_f}" "{\"schema\": \"mg.r8.retirement/0\", \"retired\": [], \"relabels\": []}\n")
    elseif(_bad STREQUAL "missing_list")
        file(WRITE "${_f}" "{\"schema\": \"mg.r8.retirement/1\", \"retired\": []}\n")
    elseif(_bad STREQUAL "missing_name")
        file(WRITE "${_f}" "{\"schema\": \"mg.r8.retirement/1\", \"retired\": [{\"former_disposition\": \"retire-candidate\"}], \"relabels\": []}\n")
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" "-DT=${_f}" -P "${_probe}" RESULT_VARIABLE _rc OUTPUT_VARIABLE _o ERROR_VARIABLE _e)
    _t("malformed table (${_bad}) stops the run" NOT _rc EQUAL 0)
endforeach()

if(_failures GREATER 0)
    message(FATAL_ERROR "retirement_tl009.cmake: ${_failures} of ${_cases} cases failed")
endif()
message(STATUS "retirement_tl009.cmake: all ${_cases} cases ok")
