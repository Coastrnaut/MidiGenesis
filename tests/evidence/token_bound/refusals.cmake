# evidence.r8_token_bound_refusals (MG-1153, US2): every input refusal of contracts/token-bound.md steps 1-8 gives its
# exit and error code and writes no report.
#   cmake -DEXE=<mg_evidence> -DSRC=<tests/evidence/token_bound> -DWORK=<dir> -P refusals.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(F "${SRC}/fixtures")
set(failures "")

function(refused fixture want_rc want_code want_text)
    set(out "${WORK}/${fixture}.report.json")
    execute_process(COMMAND "${EXE}" token-bound --check --in "${F}/${fixture}" --prices "${F}/prices.json"
                            --ended-lanes "${F}/ended-lanes.tsv" --out "${out}" --json
                    RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 120)
    string(REPLACE "\r" "" t "${o}${e}")
    set(bad "")
    if(NOT rc STREQUAL "${want_rc}" OR NOT t MATCHES "\"code\": \"${want_code}\"")
        set(bad "${fixture}: exit ${rc} (want ${want_rc} ${want_code}): ${t}")
    else()
        string(FIND "${t}" "${want_text}" at)
        if(at EQUAL -1)
            set(bad "${fixture}: message lacks '${want_text}': ${t}")
        elseif(EXISTS "${out}")
            set(bad "${fixture}: a report was written after a refusal")
        endif()
    endif()
    if(bad)
        set(failures ${failures} "${bad}" PARENT_SCOPE)
    endif()
endfunction()

refused(extra-q10.tsv 7 token_bound.extra_column "column q10")
refused(extra-score.tsv 7 token_bound.extra_column "column score")
refused(missing-column.tsv 7 token_bound.missing_column "column cache_read")
refused(unended-lane.tsv 7 token_bound.lane_not_ended "lane L9")
refused(overflow.tsv 7 token_bound.overflow "row r01")
refused(negative.tsv 7 token_bound.bad_value "column input")
refused(non-integer.tsv 7 token_bound.bad_value "column input")
refused(empty.tsv 7 token_bound.no_rows "no rows")
refused(duplicate-id.tsv 7 token_bound.bad_value "duplicate")
refused(field-count.tsv 7 token_bound.bad_value "13 fields")
refused(partial-usage.tsv 7 token_bound.partial_usage "row r01")

# A missing --check is a usage error; a forbidden path is refused before any file is opened.
execute_process(COMMAND "${EXE}" token-bound --in "${F}/pass.tsv" --prices "${F}/prices.json"
                        --ended-lanes "${F}/ended-lanes.tsv" --out "${WORK}/x.json"
                RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET)
if(NOT rc STREQUAL "2" OR EXISTS "${WORK}/x.json")
    list(APPEND failures "missing --check: exit ${rc}")
endif()
execute_process(COMMAND "${EXE}" token-bound --check --in "${WORK}/r6-holdout/none.tsv" --prices "${F}/prices.json"
                        --ended-lanes "${F}/ended-lanes.tsv" --out "${WORK}/y.json" --json
                RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e)
if(NOT rc STREQUAL "7" OR NOT "${o}${e}" MATCHES "token_bound.forbidden_path" OR EXISTS "${WORK}/y.json")
    list(APPEND failures "holdout path: exit ${rc}: ${o}${e}")
endif()

if(failures)
    string(REPLACE ";" "\n  " f "${failures}")
    message(FATAL_ERROR "r8_token_bound_refusals failed:\n  ${f}")
endif()
message("r8_token_bound_refusals: OK")
