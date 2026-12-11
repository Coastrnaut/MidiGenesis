# MG-1150 NE6' pair driver tests (contracts/ne6-cli.md CTest table), label ne6. Each case uses its own temporary folder
# under the build tree, the mock adapter and no key file. ne6.reserve_last_2u (the two-driver race on one journal) is
# registered when the MG-1079 block-reservation surface is in the tree (tasks.md T002 gap note).
add_executable(mg_ne6_cell_stub "${CMAKE_CURRENT_LIST_DIR}/cell_stub.cpp")
target_link_libraries(mg_ne6_cell_stub PRIVATE mg_core)
add_executable(mg_ne6_test "${CMAKE_CURRENT_LIST_DIR}/ne6_test.cpp")
target_link_libraries(mg_ne6_test PRIVATE mg_evidence_lib)
add_dependencies(mg_ne6_test mg_evidence mg_ne6_cell_stub)
foreach(case order_resume block_kinds cell_workspace guards no_second_journal)
    add_test(NAME ne6.${case}
             COMMAND mg_ne6_test ${case} --exe "$<TARGET_FILE:mg_evidence>" --stub "$<TARGET_FILE:mg_ne6_cell_stub>"
                     --fixtures "${CMAKE_CURRENT_LIST_DIR}/fixtures" --work "${CMAKE_BINARY_DIR}/evidence/ne6/${case}"
                     --repo "${PROJECT_SOURCE_DIR}")
    set_tests_properties(ne6.${case} PROPERTIES LABELS ne6 TIMEOUT 900 PASS_REGULAR_EXPRESSION "ne6_test ${case}: OK")
endforeach()
