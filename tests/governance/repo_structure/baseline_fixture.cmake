# MG-1009 (reengineering backlog F06-a, R8F06-AC02/AC03) CTest governance.r8_baseline_fixture (judged by its exit code).
#   cmake -DREPO_CHECK=<mg_repo_check> -DSOURCE=<repo root> -DWORK=<dir> -P baseline_fixture.cmake
# Runs `timing-summary` and `coverage-denominator` on the planted files in tests/governance/repo_structure/baseline_fixture/ (no
# timing sample of the product, no test run) and compares the outputs with the hand-checked expected files there:
# medians, ranges and raw values per group, the not-comparable, stale and failed exclusions, the comparison ratios and
# `insufficient samples` flags, the refused cross-host and cross-test-set comparisons (exit 1), the denominator counts
# and the uncatalogued-test defect (exit 1). Every run is repeated once for byte identity.
cmake_minimum_required(VERSION 3.25)
foreach(v REPO_CHECK SOURCE WORK)
    if(NOT ${v})
        message(FATAL_ERROR "r8_baseline_fixture: ${v} is required")
    endif()
endforeach()
set(F "${SOURCE}/tests/governance/repo_structure/baseline_fixture")
set(E "${F}/expected")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(FAILS 0)

# check(<label> <want exit> <regex> <out dir> <args>...): runs the checker twice into <out dir> and <out dir>-again.
macro(check label want regex out)
    foreach(pass "" "-again")
        execute_process(COMMAND "${REPO_CHECK}" ${ARGN} --out "${WORK}/${out}${pass}"
                        RESULT_VARIABLE rc OUTPUT_VARIABLE so ERROR_VARIABLE se TIMEOUT 300)
        if(NOT "${rc}" STREQUAL "${want}" OR NOT "${so}${se}" MATCHES "${regex}")
            message(NOTICE "FAIL ${label}${pass}: exit ${rc}, expected ${want} and '${regex}'\n${so}${se}")
            math(EXPR FAILS "${FAILS} + 1")
        endif()
    endforeach()
endmacro()

# same(<label> <actual> <expected>): byte-identical files (line endings normalised).
macro(same label actual expected)
    if(NOT EXISTS "${actual}" OR NOT EXISTS "${expected}")
        message(NOTICE "FAIL ${label}: missing ${actual} or ${expected}")
        math(EXPR FAILS "${FAILS} + 1")
    else()
        file(READ "${actual}" ta)
        file(READ "${expected}" te)
        string(REPLACE "\r\n" "\n" ta "${ta}")
        string(REPLACE "\r\n" "\n" te "${te}")
        if(NOT ta STREQUAL te)
            message(NOTICE "FAIL ${label}: ${actual} differs from ${expected}\n--- got\n${ta}--- want\n${te}")
            math(EXPR FAILS "${FAILS} + 1")
        endif()
    endif()
endmacro()

set(B --baseline "${F}/base-1.manifest.json" --baseline "${F}/base-2.manifest.json"
      --baseline "${F}/base-3.manifest.json" --baseline "${F}/base-busy.manifest.json")
check(summary 0 "timing summary: OK groups=4 included=10 excluded=3" summary timing-summary
      --manifest "${F}/base-1.manifest.json" --manifest "${F}/base-2.manifest.json"
      --manifest "${F}/base-3.manifest.json" --manifest "${F}/base-busy.manifest.json")
check(compare 0 "compare warm warm-rebuild: baseline=101.000 candidate=50.000 ratio=0.495" compare timing-summary
      ${B} --candidate "${F}/cand-1.manifest.json")
check(refuse-host 1 "refused: clean clean-build: host_id differs [(]a1b2c3d4e5f60718 vs 9f8e7d6c5b4a3921[)]"
      refuse-host timing-summary --baseline "${F}/base-1.manifest.json" --candidate "${F}/other-host.manifest.json")
check(refuse-tests 1 "refused: list ctest-list: test_set differs [(]2010:1111 vs 1990:2222[)]" refuse-tests
      timing-summary --baseline "${F}/base-3.manifest.json" --candidate "${F}/other-tests.manifest.json")
check(coverage 0 "coverage denominator: OK registered=7 passed=3 failed=1 skipped=2 not_run=1 critical=2" coverage
      coverage-denominator --catalog "${F}/catalog.tsv" --config Release --platform windows
      --junit "${F}/junit.xml" --mutations "${F}/mutations.tsv")
check(uncatalogued 1 "uncatalogued test stray.uncatalogued" uncatalogued coverage-denominator
      --catalog "${F}/catalog.tsv" --config Release --platform windows --junit "${F}/junit-uncatalogued.xml")

foreach(pair "summary/summary.tsv" "summary/excluded.tsv" "compare/summary.tsv" "compare/compare.tsv"
             "refuse-host/compare.tsv" "refuse-tests/compare.tsv" "coverage/denominator.tsv" "coverage/tests.tsv"
             "coverage/mutation.tsv")
    string(REPLACE "/" "-" name "${pair}")
    same("${pair}" "${WORK}/${pair}" "${E}/${name}")
    string(REGEX REPLACE "^([^/]+)/" "\\1-again/" again "${pair}")
    same("${pair} (again)" "${WORK}/${again}" "${E}/${name}")
endforeach()

# No checkout or work path in any output.
file(GLOB_RECURSE outs "${WORK}/*")
foreach(o IN LISTS outs)
    file(READ "${o}" t)
    foreach(p "${SOURCE}" "${WORK}")
        string(FIND "${t}" "${p}" at)
        if(NOT at EQUAL -1)
            message(NOTICE "FAIL ${o} holds a checkout or work path")
            math(EXPR FAILS "${FAILS} + 1")
        endif()
    endforeach()
endforeach()

if(FAILS GREATER 0)
    message(FATAL_ERROR "r8_baseline_fixture: ${FAILS} failure(s)")
endif()
message(NOTICE "r8_baseline_fixture: OK (summary, exclusions, comparison, 2 refusals, denominator, uncatalogued "
               "defect, byte-identical reruns)")
