# MG-754 (R6-244): the evidence pack's generated studio CLI reference
# (docs/lab/engineering/rounds/round6/evidence-release/cli.md). MG-964: `evidence.py cli-reference` was replaced by the
# catalog page target (MG-916, `mg_core_tests r6_studio_catalog_check cli_reference <cli.md> [--write]`); the two tests
# keep their names and run cli_reference_check.cmake over it (complete adds a planted page missing one command).
# Included by tests/r6/experiments.cmake (CMAKE_CURRENT_SOURCE_DIR is tests/). Offline, 0 USD.
# mg_core_tests is created after this file, by mg_finalize_test_runners() at the end of tests/CMakeLists.txt, so an
# if(TARGET mg_core_tests) here is always false and the two tests were never registered (MAC-TEST-043); the generator
# expression resolves at generate time, as in tests/evidence/CMakeLists.txt (MG-916).
if(MIDIGENESIS_BUILD_TESTS)
    foreach(_mg754_mode IN ITEMS complete deterministic)
        add_test(NAME governance.r6_cli_reference_${_mg754_mode}
                 COMMAND ${CMAKE_COMMAND} "-DTESTS_EXE=$<TARGET_FILE:mg_core_tests>" "-DROOT=${PROJECT_SOURCE_DIR}"
                         "-DWORK=${CMAKE_BINARY_DIR}/r6_cli_reference_${_mg754_mode}" -DMODE=${_mg754_mode}
                         -P "${CMAKE_CURRENT_SOURCE_DIR}/r6/cli_reference/cli_reference_check.cmake")
        set_tests_properties(governance.r6_cli_reference_${_mg754_mode} PROPERTIES LABELS governance TIMEOUT 300
                             PASS_REGULAR_EXPRESSION "r6_cli_reference_${_mg754_mode}: OK")
        if(_mg754_mode STREQUAL "complete")
            set_property(TEST governance.r6_cli_reference_complete APPEND PROPERTY LABELS generated-staleness)  # cmake/regen_generated.cmake
        endif()
    endforeach()
endif()
