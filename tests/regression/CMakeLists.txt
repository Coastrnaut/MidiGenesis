# Per-area test list: regression (MG-652, RP-167 P4). Included by tests/CMakeLists.txt with include(), so
# CMAKE_CURRENT_SOURCE_DIR is tests/ and CMAKE_CURRENT_BINARY_DIR is the tests build directory. Moved verbatim
# from tests/CMakeLists.txt; register new tests of this area here.

# ---- MG-288 musical regression library (Qt-free; runs in every preset incl. core-only) ----
# Pins: tests/fixtures/regression/library_vN.txt (highest N). Contrasts and intentional exceptions live in
# tests/support/regression_library.h and cannot be re-pinned. Re-pin writes into the build tree in tests only.
mg_test_program(mg_core_tests regression_tool tools/regression_tool.cpp)
target_link_libraries(regression_tool PRIVATE mg_core)
mg_apply_flags(regression_tool)
add_test(NAME core.regression_library COMMAND mg_core_tests regression_tool check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.regression_library PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "regression: OK ")
add_test(NAME core.regression_selftest COMMAND mg_core_tests regression_tool selftest "${PROJECT_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/regression-selftest")
set_tests_properties(core.regression_selftest PROPERTIES TIMEOUT 600 PASS_REGULAR_EXPRESSION "selftest: OK ")
set(MG_REG_OUT "${CMAKE_BINARY_DIR}/regression-repin")
function(mg_regression_expect name expect args)
    add_test(NAME core.regression_${name} COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_core_tests>" "-DPROGRAM=regression_tool" "-DARGS=${args}" "-DEXPECT=${expect}" ${ARGN}
             -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_expect.cmake")
    set_tests_properties(core.regression_${name} PROPERTIES TIMEOUT 600)
endfunction()
add_test(NAME core.regression_repin_clean COMMAND ${CMAKE_COMMAND} -E rm -rf "${MG_REG_OUT}" "${MG_REG_OUT}-refused")
set_tests_properties(core.regression_repin_clean PROPERTIES FIXTURES_SETUP regression_repin_clean)
mg_regression_expect(repin_no_reason 2 "repin|${PROJECT_SOURCE_DIR}|--out-dir|${MG_REG_OUT}-refused" "-DREGEX=reason" "-DABSENT=${MG_REG_OUT}-refused")
mg_regression_expect(repin_empty_reason 2 "repin|${PROJECT_SOURCE_DIR}|--out-dir|${MG_REG_OUT}-refused|--reason|" "-DABSENT=${MG_REG_OUT}-refused")
mg_regression_expect(repin_new 0 "repin|${PROJECT_SOURCE_DIR}|--out-dir|${MG_REG_OUT}|--reason|ctest: repin into the build tree" "-DREGEX=wrote .*library_v[0-9]+[.]txt")
mg_regression_expect(repin_exists 3 "repin|${PROJECT_SOURCE_DIR}|--out-dir|${MG_REG_OUT}|--reason|ctest: must refuse to overwrite" "-DREGEX=exists")
mg_regression_expect(check_missing_pins 1 "check-file|${PROJECT_SOURCE_DIR}|${MG_REG_OUT}/no-such-pins.txt")
set_tests_properties(core.regression_repin_no_reason core.regression_repin_empty_reason PROPERTIES FIXTURES_REQUIRED regression_repin_clean)
set_tests_properties(core.regression_repin_new PROPERTIES FIXTURES_REQUIRED regression_repin_clean FIXTURES_SETUP regression_repin_written)
set_tests_properties(core.regression_repin_exists PROPERTIES FIXTURES_REQUIRED regression_repin_written)

# ---- MG-289 performance profiling (Qt-free; runs in every preset incl. core-only) ----
# Default gate: generous ceilings only (p50 <= 100x Release-baseline p50 + 2 s for optimized builds, 1000x + 2 s for
# Debug; peak working set <= 4x + 512 MiB), 1 warm-up + 3 repetitions, robust to concurrent builds. Tight budgets are
# opt-in (-DMIDIGENESIS_PERF_BUDGETS=ON, Release configuration only, label "perf"). Baseline:
# tests/regression/benchmarks/perf-baseline-v1.json (machine recorded inside).
option(MIDIGENESIS_PERF_BUDGETS "Register the opt-in tight performance budget test (Release only)" OFF)
mg_test_program(mg_core_tests profile_tool tools/profile_tool.cpp)
target_link_libraries(profile_tool PRIVATE mg_core)
if(WIN32)
    target_link_libraries(profile_tool PRIVATE psapi)
endif()
mg_apply_flags(profile_tool)
add_test(NAME perf.selftest COMMAND mg_core_tests profile_tool selftest)
set_tests_properties(perf.selftest PROPERTIES PASS_REGULAR_EXPRESSION "selftest: OK")
# perf.ceiling and perf.budget_tight stay RUN_SERIAL: they time workloads against the recorded performance budgets.
add_test(NAME perf.ceiling COMMAND mg_core_tests profile_tool check "${PROJECT_SOURCE_DIR}" --tier ceiling)
set_tests_properties(perf.ceiling PROPERTIES TIMEOUT 3600 PASS_REGULAR_EXPRESSION "perf: OK tier=ceiling" RUN_SERIAL TRUE)
function(mg_perf_expect name expect args)
    add_test(NAME perf.${name} COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_core_tests>" "-DPROGRAM=profile_tool" "-DARGS=${args}" "-DEXPECT=${expect}" ${ARGN}
             -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_expect.cmake")
endfunction()
mg_perf_expect(run_unknown_workload 2 "run|${PROJECT_SOURCE_DIR}|no_such_workload|0|1" "-DREGEX=unknown workload")
mg_perf_expect(run_bad_reps 2 "run|${PROJECT_SOURCE_DIR}|idle|0|0")
mg_perf_expect(baseline_refuses_overwrite 3 "baseline|${PROJECT_SOURCE_DIR}|--out|${PROJECT_SOURCE_DIR}/tests/regression/benchmarks/perf-baseline-v1.json|--revision|x|--load-note|ctest" "-DREGEX=never overwritten")
mg_perf_expect(baseline_requires_note 2 "baseline|${PROJECT_SOURCE_DIR}|--out|${CMAKE_BINARY_DIR}/perf-never-written.json" "-DABSENT=${CMAKE_BINARY_DIR}/perf-never-written.json")
mg_perf_expect(run_deterministic_short 0 "run|${PROJECT_SOURCE_DIR}|compose_short|1|2" "-DREGEX=RESULT workload=compose_short .*hash=[0-9a-f]+")
# Only meaningful in the unoptimized configuration: the tight tier must refuse (exit 2) instead of reporting a pass.
add_test(NAME perf.tight_refused_unoptimized CONFIGURATIONS Debug COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_core_tests>" "-DPROGRAM=profile_tool"
         "-DARGS=check|${PROJECT_SOURCE_DIR}|--tier|tight" "-DEXPECT=2" "-DREGEX=Not a pass" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_expect.cmake")
if(MIDIGENESIS_PERF_BUDGETS)
    add_test(NAME perf.budget_tight CONFIGURATIONS Release COMMAND mg_core_tests profile_tool check "${PROJECT_SOURCE_DIR}" --tier tight)
    set_tests_properties(perf.budget_tight PROPERTIES LABELS perf TIMEOUT 3600 RUN_SERIAL TRUE PASS_REGULAR_EXPRESSION "perf: OK tier=tight")
endif()

# ---- MG-290 research iteration: planner resolves every preset form (named or inline), Qt-free, every preset ----
mg_test_program(mg_core_tests planner_forms_check tools/planner_forms_check.cpp)
target_link_libraries(planner_forms_check PRIVATE mg_core)
mg_apply_flags(planner_forms_check)
add_test(NAME core.planner_inline_forms COMMAND mg_core_tests planner_forms_check)
set_tests_properties(core.planner_inline_forms PROPERTIES PASS_REGULAR_EXPRESSION "planner_forms_check: OK")

# ---- MG-291 quality release gate: Qt-free probe (every preset) + committed-report check and negative suite ----
mg_test_program(mg_core_tests quality_probe tools/quality_probe.cpp)
target_link_libraries(quality_probe PRIVATE mg_core)
mg_apply_flags(quality_probe)
add_test(NAME core.quality_probe COMMAND mg_core_tests quality_probe)
set_tests_properties(core.quality_probe PROPERTIES PASS_REGULAR_EXPRESSION "quality_probe: OK")
# governance.quality_gate(_negative): mg_repo_check quality-gate through cmake/QualityGate.cmake,
# tests/repo_check/batches/r6-283.cmake (MG-858); the negative suite still uses this tree's quality_probe.

# ---- MG-297 offline release regression: fast parts only (the full run is cmake/release_regression.cmake, opt-in) ----
# governance.offline_probe_selftest, governance.offline_probe_negative and release.offline_smoke: mg_repo_check
# offline-probe, tests/repo_check/batches/r6-282.cmake (MG-857).
# MG-857, FR-008: the runner's manifest, and the steps skipped after a failure, on an empty project of its own. Judged by its
# exit code (the driver stops with FATAL_ERROR on any failure).
add_test(NAME governance.release_regression_runner
    COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_BINARY_DIR}/release_regression_runner"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/regression/release_regression_runner_test.cmake")
set_tests_properties(governance.release_regression_runner PROPERTIES TIMEOUT 300 LABELS governance)
# MG-867 (R6-291): the round-2 evidence map check is retired; last verdicts in
# docs/lab/engineering/rounds/round6/retired-checks.md.

# ---- RP-180 #7 X1 census in CI (rse-02, rse-05) ----
# The paper's X1 determinism census (20 lab MGL fixtures x seeds 1-3 through `mgl compile`, 24 held-out briefs x
# seeds 1-3 through `generate --prompt`) is compiled with this build and every input and SMF hash is compared with the
# committed table tests/fixtures/x1_census/hashes_v3.tsv (re-write with -DWRITE/-DREASON, see the driver header).
# regression.x1_census_negative plants one changed SMF hash and one changed input hash in a copy of the table and
# requires exactly those two defects. midigenesis links mg_core only (no Qt).
if(TARGET midigenesis)
    add_test(NAME regression.x1_census
        COMMAND ${CMAKE_COMMAND} "-DMG=$<TARGET_FILE:midigenesis>" "-DROOT=${PROJECT_SOURCE_DIR}"
                "-DTABLE=${MG_FIXTURE_DIR}/x1_census/hashes_v3.tsv" "-DWORK=${CMAKE_BINARY_DIR}/x1_census"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/x1_census.cmake")
    set_tests_properties(regression.x1_census PROPERTIES PASS_REGULAR_EXPRESSION "x1_census: OK 132 outputs" TIMEOUT 900)
    add_test(NAME regression.x1_census_negative
        COMMAND ${CMAKE_COMMAND} "-DMG=$<TARGET_FILE:midigenesis>" "-DROOT=${PROJECT_SOURCE_DIR}"
                "-DTABLE=${MG_FIXTURE_DIR}/x1_census/hashes_v3.tsv" "-DWORK=${CMAKE_BINARY_DIR}/x1_census_negative"
                "-DCENSUS=${CMAKE_CURRENT_SOURCE_DIR}/cmake/x1_census.cmake"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/x1_census_negative.cmake")
    set_tests_properties(regression.x1_census_negative PROPERTIES PASS_REGULAR_EXPRESSION "x1_census negative: OK" TIMEOUT 1800)
    # MG-1246: the contour_wave lead (sine through mg::pmath) pinned over 3 presets x seeds 1-3 (X8 census).
    add_test(NAME regression.x8_contour_wave_census
        COMMAND ${CMAKE_COMMAND} "-DMG=$<TARGET_FILE:midigenesis>" "-DTABLE=${MG_FIXTURE_DIR}/x8_census/contour_wave_v2.tsv"
                "-DWORK=${CMAKE_BINARY_DIR}/x8_census" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/x8_contour_wave_census.cmake")
    set_tests_properties(regression.x8_contour_wave_census PROPERTIES PASS_REGULAR_EXPRESSION "x8_contour_wave_census: OK 9 outputs" TIMEOUT 600)
endif()
