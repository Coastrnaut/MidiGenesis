# MG-973 (the platform plan HB) US3: shared steps of the re-pointed verdict drivers (results_registry.cmake, validity_summary.cmake,
# validity_cards.cmake). A driver copies the governed round-6 folders of the repository into a work folder, plants one
# failing input at a time there and requires a failing verdict from `mg_evidence`, then requires `ok` on the repository.
# It prints its unchanged OK line only when both hold; otherwise one `FAIL <case>: ...` line per problem and a fatal
# error. Nothing in the repository is written except what the checked command itself writes under out/.
foreach(_v EVIDENCE ROOT WORK)
    if(NOT ${_v})
        message(FATAL_ERROR "FAIL usage: pass -D${_v}=")
    endif()
endforeach()
set(VERDICT_FAILS "")
set(R6 "docs/lab/engineering/rounds/round6")
set(R6_CARDS "tests/resources/generated/engineering/rounds/round6/metric-cards")

function(verdict_fail case what)
    set(VERDICT_FAILS "${VERDICT_FAILS};${case}" PARENT_SCOPE)
    message("FAIL ${case}: ${what}")
endfunction()

# A fresh copy of the governed folders in WORK/<name>; sets <name>_DIR in the caller.
function(verdict_copy name)
    set(_w "${WORK}/${name}")
    file(REMOVE_RECURSE "${_w}")
    file(MAKE_DIRECTORY "${_w}/docs/lab/engineering/rounds" "${_w}/scripts/experiments")
    file(COPY "${ROOT}/docs/lab/round6" DESTINATION "${_w}/docs/lab")
    file(COPY "${ROOT}/${R6}" DESTINATION "${_w}/docs/lab/engineering/rounds")
    # MG-1112: the generated metric cards live under tests/resources/generated.
    file(COPY "${ROOT}/${R6_CARDS}" DESTINATION "${_w}/tests/resources/generated/engineering/rounds/round6")
    file(GLOB _json "${ROOT}/scripts/experiments/*.json")
    file(COPY ${_json} DESTINATION "${_w}/scripts/experiments")
    set(${name}_DIR "${_w}" PARENT_SCOPE)
endfunction()

# Runs `mg_evidence <args...>`; sets VERDICT_RC, VERDICT_OUT (stdout and stderr) and VERDICT_OK (exit 0 and
# outcome ok) in the caller.
function(verdict_run)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env QT_QPA_PLATFORM=offscreen "${EVIDENCE}" ${ARGN}
                    RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err TIMEOUT 600)
    set(_ok FALSE)
    if(_rc EQUAL 0)
        string(JSON _outcome ERROR_VARIABLE _jerr GET "${_out}" outcome)
        if(NOT _jerr AND _outcome STREQUAL "ok")
            set(_ok TRUE)
        endif()
    endif()
    set(VERDICT_RC "${_rc}" PARENT_SCOPE)
    set(VERDICT_OUT "${_out}${_err}" PARENT_SCOPE)
    set(VERDICT_OK ${_ok} PARENT_SCOPE)
endfunction()

# Replaces the first occurrence of `from` in a file; fails the case when it is absent.
function(verdict_replace case file from to)
    file(READ "${file}" _t)
    string(FIND "${_t}" "${from}" _at)
    if(_at LESS 0)
        verdict_fail("${case}" "planting failed: '${from}' not in ${file}")
        set(VERDICT_FAILS "${VERDICT_FAILS}" PARENT_SCOPE)
        return()
    endif()
    string(LENGTH "${from}" _n)
    string(SUBSTRING "${_t}" 0 ${_at} _head)
    math(EXPR _rest "${_at} + ${_n}")
    string(SUBSTRING "${_t}" ${_rest} -1 _tail)
    file(WRITE "${file}" "${_head}${to}${_tail}")
endfunction()

# Requires a failing verdict (and, when given, a text in the output) for one planted case.
macro(verdict_expect_failing case needle)
    if(VERDICT_OK)
        verdict_fail("${case}" "the planted input was accepted: ${VERDICT_OUT}")
    elseif(NOT "${needle}" STREQUAL "")
        string(FIND "${VERDICT_OUT}" "${needle}" _found)
        if(_found LESS 0)
            verdict_fail("${case}" "the failing verdict does not name '${needle}': ${VERDICT_OUT}")
        endif()
    endif()
endmacro()

macro(verdict_finish ok_line)
    if(VERDICT_FAILS)
        message(FATAL_ERROR "FAIL verdict driver: ${VERDICT_FAILS}")
    endif()
    message("${ok_line}")
endmacro()
