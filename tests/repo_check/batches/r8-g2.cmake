# Round 8 group G2 census and baseline (round8/mg-1005-1010-census). One batch file per group, globbed by
# tests/repo_check/CMakeLists.txt, so the group edits no shared registration list.
# MG-1005 (refactor group F05-AC02, refactor group F05-AC05): test census from the CTest json-v1 listing (no test run) with a bounded inventory.
mg_add_repo_check(NAME governance.r8_test_census_selftest CHECK test-census ARGS --self-test
    PASS_REGULAR_EXPRESSION "test-census self-test: OK")
add_test(NAME governance.r8_test_census
    COMMAND ${CMAKE_COMMAND} "-DCTEST=${CMAKE_CTEST_COMMAND}" "-DBUILD_DIR=${CMAKE_BINARY_DIR}" "-DCONFIG=$<CONFIG>"
            "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DSOURCE=${PROJECT_SOURCE_DIR}" "-DGIT=${GIT_EXECUTABLE}"
            "-DWORK=${CMAKE_BINARY_DIR}/r8_test_census"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/test_census.cmake")
# Judged by its exit code (the driver stops with FATAL_ERROR on any failure), so no test-honesty reason is needed.
set_tests_properties(governance.r8_test_census PROPERTIES TIMEOUT 600 LABELS "governance")
# MG-1006 (R8F05-AC01/AC03/AC04/AC06): LOC classification, regex census, dependency graph and docs-read trace.
mg_add_repo_check(NAME governance.r8_loc_census_selftest CHECK loc-census ARGS --self-test
    PASS_REGULAR_EXPRESSION "loc-census self-test: OK")
mg_add_repo_check(NAME governance.r8_loc_census CHECK loc-census
    ARGS --classes tests/governance/repo_structure/loc-classes.tsv --out "${CMAKE_BINARY_DIR}/r8_loc_census")
mg_add_repo_check(NAME governance.r8_regex_census_selftest CHECK regex-census ARGS --self-test
    PASS_REGULAR_EXPRESSION "regex-census self-test: OK")
mg_add_repo_check(NAME governance.r8_regex_census CHECK regex-census
    ARGS --purposes tests/governance/repo_structure/regex-purposes.tsv --out "${CMAKE_BINARY_DIR}/r8_regex_census"
         --reviewed-files src/orchestration/roles/role.cpp,src/mcp/resources.cpp,src/analysis/corpus_holdout.cpp,src/mgl/schema.cpp)  # MG-1032
mg_add_repo_check(NAME governance.r8_dep_graph_selftest CHECK dep-graph ARGS --self-test
    PASS_REGULAR_EXPRESSION "dep-graph self-test: OK")
mg_add_repo_check(NAME governance.r8_read_trace_selftest CHECK read-trace ARGS --self-test
    PASS_REGULAR_EXPRESSION "read-trace self-test: OK")
# Test-only fixture program: builds a docs path at run time and records its read (FR-014).
add_executable(mg_r8_read_trace_fixture "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/read_trace_fixture.cpp")
add_test(NAME governance.r8_read_trace_fixture
    COMMAND ${CMAKE_COMMAND} "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>"
            "-DFIXTURE=$<TARGET_FILE:mg_r8_read_trace_fixture>" "-DSOURCE=${PROJECT_SOURCE_DIR}"
            "-DWORK=${CMAKE_BINARY_DIR}/r8_read_trace"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/read_trace.cmake")
set_tests_properties(governance.r8_read_trace_fixture PROPERTIES TIMEOUT 300 LABELS "governance")
# Skipped (never passed) where the host has no Ninja or cannot configure the fixture with the build's compiler.
add_test(NAME governance.r8_dep_graph_fixture
    COMMAND ${CMAKE_COMMAND} "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DSOURCE=${PROJECT_SOURCE_DIR}"
            "-DWORK=${CMAKE_BINARY_DIR}/r8_dep_graph" "-DCXX=${CMAKE_CXX_COMPILER}"
            "-DMAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}" "-DGENERATOR=${CMAKE_GENERATOR}" "-DBUILD_DIR=${CMAKE_BINARY_DIR}"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/dep_graph.cmake")
set_tests_properties(governance.r8_dep_graph_fixture PROPERTIES TIMEOUT 600 LABELS "governance"
    SKIP_REGULAR_EXPRESSION "SKIPPED:")
# MG-1007 (R8F24-AC01/AC05/AC06): capability catalog per preset/platform from the census listing (no test run).
mg_add_repo_check(NAME governance.r8_capability_catalog_selftest CHECK capability-catalog ARGS --self-test
    PASS_REGULAR_EXPRESSION "capability-catalog self-test: OK")
add_test(NAME governance.r8_capability_catalog
    COMMAND ${CMAKE_COMMAND} "-DCTEST=${CMAKE_CTEST_COMMAND}" "-DBUILD_DIR=${CMAKE_BINARY_DIR}" "-DCONFIG=$<CONFIG>"
            "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DSOURCE=${PROJECT_SOURCE_DIR}"
            "-DWORK=${CMAKE_BINARY_DIR}/r8_capability_catalog"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/catalog_run.cmake")
# Judged by its exit code (the driver stops with FATAL_ERROR on any failure).
set_tests_properties(governance.r8_capability_catalog PROPERTIES TIMEOUT 600 LABELS "governance")
# MG-1008 (refactor group F28-AC01..AC03 tooling): build timing runner additions proven on the planted fixture project only.
add_test(NAME governance.r8_build_timing_fixture
    COMMAND ${CMAKE_COMMAND} "-DSOURCE=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_BINARY_DIR}/r8_build_timing"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/build_timing_fixture.cmake")
# Judged by its exit code (the driver stops with FATAL_ERROR on any failure).
set_tests_properties(governance.r8_build_timing_fixture PROPERTIES TIMEOUT 600 LABELS "governance")
# MG-1009 (refactor group F06-AC01..AC03): timing summary and coverage denominator (planted inputs only; no timing sample of the
# product) and the repeatable musical baseline (five development cases, offline, independent SMF reader).
mg_add_repo_check(NAME governance.r8_timing_summary_selftest CHECK timing-summary ARGS --self-test
    PASS_REGULAR_EXPRESSION "timing-summary self-test: OK")
mg_add_repo_check(NAME governance.r8_coverage_denominator_selftest CHECK coverage-denominator ARGS --self-test
    PASS_REGULAR_EXPRESSION "coverage-denominator self-test: OK")
add_test(NAME governance.r8_baseline_fixture
    COMMAND ${CMAKE_COMMAND} "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DSOURCE=${PROJECT_SOURCE_DIR}"
            "-DWORK=${CMAKE_BINARY_DIR}/r8_baseline_fixture"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/baseline_fixture.cmake")
# Judged by its exit code (the driver stops with FATAL_ERROR on any failure).
set_tests_properties(governance.r8_baseline_fixture PROPERTIES TIMEOUT 300 LABELS "governance")
add_test(NAME governance.r8_baseline_repeatable
    COMMAND ${CMAKE_COMMAND} -DMODE=test "-DCLI=$<TARGET_FILE:midigenesis>" "-DORACLE=$<TARGET_FILE:mg_oracle_smf>"
            "-DOUT=${CMAKE_BINARY_DIR}/r8_baseline_repeatable"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/baseline_repeatable.cmake")
# Judged by its exit code (the driver stops with FATAL_ERROR on any failure).
set_tests_properties(governance.r8_baseline_repeatable PROPERTIES TIMEOUT 900 LABELS "governance")
# MG-1010 (refactor group F06-AC04): musical baseline on development input (offline generation with requested tempo and key, read
# by the independent SMF reader; objective deviations only, no score, not auditioned). AC05/AC06 stay not evaluated.
mg_add_repo_check(NAME governance.r8_musical_baseline_selftest CHECK musical-baseline ARGS --self-test
    PASS_REGULAR_EXPRESSION "musical-baseline self-test: OK")
add_test(NAME governance.r8_musical_baseline
    COMMAND ${CMAKE_COMMAND} -DMODE=test "-DCLI=$<TARGET_FILE:midigenesis>" "-DORACLE=$<TARGET_FILE:mg_oracle_smf>"
            "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DSOURCE=${PROJECT_SOURCE_DIR}"
            "-DOUT=${CMAKE_BINARY_DIR}/r8_musical_baseline"
            -P "${PROJECT_SOURCE_DIR}/tests/governance/repo_structure/musical_baseline.cmake")
# Judged by its exit code (the driver stops with FATAL_ERROR on any failure).
set_tests_properties(governance.r8_musical_baseline PROPERTIES TIMEOUT 900 LABELS "governance")
