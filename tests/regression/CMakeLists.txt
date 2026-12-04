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
# docs/lab/engineering/benchmarks/perf-baseline-v1.json (machine recorded inside).
option(MIDIGENESIS_PERF_BUDGETS "Register the opt-in tight performance budget test (Release only)" OFF)
mg_test_program(mg_core_tests profile_tool tools/profile_tool.cpp)
target_link_libraries(profile_tool PRIVATE mg_core)
if(WIN32)
    target_link_libraries(profile_tool PRIVATE psapi)
endif()
mg_apply_flags(profile_tool)
add_test(NAME perf.selftest COMMAND mg_core_tests profile_tool selftest)
set_tests_properties(perf.selftest PROPERTIES PASS_REGULAR_EXPRESSION "selftest: OK")
add_test(NAME perf.ceiling COMMAND mg_core_tests profile_tool check "${PROJECT_SOURCE_DIR}" --tier ceiling)
set_tests_properties(perf.ceiling PROPERTIES TIMEOUT 3600 PASS_REGULAR_EXPRESSION "perf: OK tier=ceiling" RUN_SERIAL TRUE)
function(mg_perf_expect name expect args)
    add_test(NAME perf.${name} COMMAND ${CMAKE_COMMAND} "-DEXE=$<TARGET_FILE:mg_core_tests>" "-DPROGRAM=profile_tool" "-DARGS=${args}" "-DEXPECT=${expect}" ${ARGN}
             -P "${CMAKE_CURRENT_SOURCE_DIR}/cli/mgl_expect.cmake")
endfunction()
mg_perf_expect(run_unknown_workload 2 "run|${PROJECT_SOURCE_DIR}|no_such_workload|0|1" "-DREGEX=unknown workload")
mg_perf_expect(run_bad_reps 2 "run|${PROJECT_SOURCE_DIR}|idle|0|0")
mg_perf_expect(baseline_refuses_overwrite 3 "baseline|${PROJECT_SOURCE_DIR}|--out|${PROJECT_SOURCE_DIR}/docs/lab/engineering/benchmarks/perf-baseline-v1.json|--revision|x|--load-note|ctest" "-DREGEX=never overwritten")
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
if(Python3_FOUND)
    # Default runs check the committed report's internal consistency only; the release check
    # (`quality_gate.py check --build-dir ... --probe ...`) also requires every registered test in the recorded run.
    add_test(NAME governance.quality_gate COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/quality_gate.py" check)
    set_tests_properties(governance.quality_gate PROPERTIES PASS_REGULAR_EXPRESSION "quality gate report: OK" TIMEOUT 600)
    add_test(NAME governance.quality_gate_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mg_unittest_parallel.py" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_quality_gate.py")
    set_tests_properties(governance.quality_gate_negative PROPERTIES TIMEOUT 1200 ENVIRONMENT
        "MG_BUILD_DIR=${CMAKE_BINARY_DIR};MG_CONFIG=$<CONFIG>;MG_PROBE=$<TARGET_FILE:mg_core_tests>;MG_PROBE_PROGRAM=quality_probe")
endif()

# ---- MG-297 offline release regression: fast parts only (the full run is scripts/release_regression.ps1, opt-in) ----
if(Python3_FOUND)
    add_test(NAME governance.offline_probe_selftest COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/offline_probe.py" selftest)
    set_tests_properties(governance.offline_probe_selftest PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "offline_probe selftest: OK")
    add_test(NAME governance.offline_probe_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_offline_probe.py")
    set_tests_properties(governance.offline_probe_negative PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "test_offline_probe: OK")
    add_test(NAME governance.evidence_map_negative COMMAND ${Python3_EXECUTABLE} -I "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_evidence_map.py")
    set_tests_properties(governance.evidence_map_negative PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "test_evidence_map: OK")
    # Default mode: every passed round-2 feature must have intact evidence; pending IDs are listed, not failed.
    add_test(NAME governance.evidence_map COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/evidence_map.py" check)
    set_tests_properties(governance.evidence_map PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "evidence map: OK")
    if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_studio AND TARGET midigenesis_mcp)
        # Offline smoke of the built (unpackaged) CLI, MCP server and studio under the endpoint observer.
        add_test(NAME release.offline_smoke COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/offline_probe.py" smoke
                 --origin build-tree --cli $<TARGET_FILE:midigenesis> --mcp $<TARGET_FILE:midigenesis_mcp>
                 --studio $<TARGET_FILE:midigenesis_studio> --qt-bin "${MG_QT_BIN_DIR}"
                 --out "${CMAKE_CURRENT_BINARY_DIR}/offline_smoke_$<CONFIG>.json")
        set_tests_properties(release.offline_smoke PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "offline smoke: OFFLINE")
    endif()
endif()
