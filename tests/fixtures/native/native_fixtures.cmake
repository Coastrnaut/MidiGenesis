# MG-1035 (R8F25-AC02..AC04): native fixtures replacing recorded entry archives, pilot entry E07. Included from
# tests/CMakeLists.txt after the entry tests (it needs mg_evidence and the runner's program list before finalize).
# The archive tests/r6/e07/recorded.tar.gz, its registry row and research.r6_e07 stay unchanged; the retirement mapping
# is `proposed` until X06 (specs/1035-mg-1035-minimal-c-fixtures-replacing-23/evidence/retirement-mapping.tsv).
mg_test_program(mg_core_tests r8_e07_fixture "${CMAKE_CURRENT_LIST_DIR}/e07_fixture.cpp")
target_link_libraries(r8_e07_fixture PRIVATE mg_test_harness)
target_include_directories(r8_e07_fixture PRIVATE "${PROJECT_SOURCE_DIR}/tests/harness" "${CMAKE_CURRENT_LIST_DIR}")
mg_apply_flags(r8_e07_fixture)
if(TARGET mg_evidence)
    set(_mg1035_args "-DCORE_TESTS=$<TARGET_FILE:mg_core_tests>" "-DEVIDENCE=$<TARGET_FILE:mg_evidence>"
                     "-DSRC=${PROJECT_SOURCE_DIR}" "-DPYTHON=${Python3_EXECUTABLE}")
    foreach(_mg1035 IN ITEMS base mutant faults)
        set(_mg1035_name "research.r8_e07_native_${_mg1035}")
        if(_mg1035 STREQUAL "base")
            set(_mg1035_name research.r8_e07_native)
        elseif(_mg1035 STREQUAL "faults")
            set(_mg1035_name governance.r8_native_fixture_faults)
        endif()
        add_test(NAME ${_mg1035_name}
            COMMAND ${CMAKE_COMMAND} -DMODE=${_mg1035} ${_mg1035_args}
                    "-DWORK=${CMAKE_BINARY_DIR}/r8-native/${_mg1035}"
                    -P "${CMAKE_CURRENT_LIST_DIR}/e07_native.cmake")
        set_tests_properties(${_mg1035_name} PROPERTIES TIMEOUT 600 RUN_SERIAL FALSE)
    endforeach()
    set_tests_properties(research.r8_e07_native research.r8_e07_native_mutant PROPERTIES LABELS research)
    set_tests_properties(governance.r8_native_fixture_faults PROPERTIES LABELS governance)
endif()
add_test(NAME governance.r8_e07_mutation_groups
    COMMAND ${CMAKE_COMMAND} "-DCORE_TESTS=$<TARGET_FILE:mg_core_tests>" "-DSRC=${PROJECT_SOURCE_DIR}"
            "-DWORK=${CMAKE_BINARY_DIR}/r8-native/groups" -P "${CMAKE_CURRENT_LIST_DIR}/mutation_groups.cmake")
set_tests_properties(governance.r8_e07_mutation_groups PROPERTIES TIMEOUT 300 LABELS governance)
