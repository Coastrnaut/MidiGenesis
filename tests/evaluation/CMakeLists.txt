# Per-area test list: evaluation (MG-652, RP-167 P4). Included by tests/CMakeLists.txt with include(), so
# CMAKE_CURRENT_SOURCE_DIR is tests/ and CMAKE_CURRENT_BINARY_DIR is the tests build directory. Moved verbatim
# from tests/CMakeLists.txt; register new tests of this area here.

# MG-285+: Qt-free evaluation check (paired statistics, human-study analysis on synthetic data), every preset.
mg_test_program(mg_core_tests evaluation_core_check core_standalone/evaluation_check.cpp)
target_link_libraries(evaluation_core_check PRIVATE mg_core)
mg_apply_flags(evaluation_core_check)
add_test(NAME core.evaluation_standalone COMMAND mg_core_tests evaluation_core_check)
set_tests_properties(core.evaluation_standalone PROPERTIES PASS_REGULAR_EXPRESSION "evaluation_check: OK")

# MG-285: human study analysis tool (owner/developer tool; Qt-free, every preset).
mg_test_program(mg_core_tests study_tool tools/study_tool.cpp)
target_link_libraries(study_tool PRIVATE mg_core)
mg_apply_flags(study_tool)

# MG-286: comparative benchmark tool (Qt-free, every preset). The committed tuning-set report is recomputed from
# its own cells and sample cells are regenerated exactly; a reduced run checks the pipeline end to end.
mg_test_program(mg_core_tests compare_tool tools/compare_tool.cpp)
target_link_libraries(compare_tool PRIVATE mg_core)
mg_apply_flags(compare_tool)
add_test(NAME benchmark.comparative_report COMMAND mg_core_tests compare_tool check "${PROJECT_SOURCE_DIR}")
set_tests_properties(benchmark.comparative_report PROPERTIES PASS_REGULAR_EXPRESSION "cells regenerated, 0 mismatches" TIMEOUT 900)
add_test(NAME benchmark.comparative_reduced COMMAND mg_core_tests compare_tool run --repo "${PROJECT_SOURCE_DIR}" --prompts 3 --seeds 7 --budget 4 --resamples 200)
set_tests_properties(benchmark.comparative_reduced PROPERTIES PASS_REGULAR_EXPRESSION "cells: 12" TIMEOUT 900)

# MG-287: metric validity tool (Qt-free, every preset); the committed no-human validity report must reproduce exactly.
mg_test_program(mg_core_tests validity_tool tools/validity_tool.cpp)
target_link_libraries(validity_tool PRIVATE mg_core)
mg_apply_flags(validity_tool)
add_test(NAME metrics.validity_report COMMAND mg_core_tests validity_tool check "${PROJECT_SOURCE_DIR}")
set_tests_properties(metrics.validity_report PROPERTIES PASS_REGULAR_EXPRESSION "validity report reproduced exactly" TIMEOUT 1200)

# MG-169/MG-172 key-file amendment: Qt-free key-file parser, precedence and failover policy, every preset.
mg_test_program(mg_core_tests key_accounts_check core_standalone/key_accounts_check.cpp)
target_link_libraries(key_accounts_check PRIVATE mg_core)
mg_apply_flags(key_accounts_check)
add_test(NAME core.key_accounts COMMAND mg_core_tests key_accounts_check)
set_tests_properties(core.key_accounts PROPERTIES PASS_REGULAR_EXPRESSION "key_accounts_check: OK")
# MG-1499: audition triplet-lead and triplet-percussion variants side by side over the straight beat (song unchanged).
mg_test_program(mg_core_tests triplet_audition_check core_standalone/triplet_audition_check.cpp)
target_link_libraries(triplet_audition_check PRIVATE mg_core)
mg_apply_flags(triplet_audition_check)
add_test(NAME backlog.cap_0163.ac01_triplet_variants_side_by_side COMMAND mg_core_tests triplet_audition_check)
set_tests_properties(backlog.cap_0163.ac01_triplet_variants_side_by_side PROPERTIES PASS_REGULAR_EXPRESSION "triplet_audition_check: OK" TIMEOUT 300)
# MG-1888: the richer synthetic calibration set lowers the degenerate bands of every style; degenerate bands stay flagged.
mg_test_program(mg_core_tests calibration_degenerate_check core_standalone/calibration_degenerate_check.cpp)
target_link_libraries(calibration_degenerate_check PRIVATE mg_core)
mg_apply_flags(calibration_degenerate_check)
add_test(NAME evaluation.calibration_degenerate_bands COMMAND mg_core_tests calibration_degenerate_check)
set_tests_properties(evaluation.calibration_degenerate_bands PROPERTIES PASS_REGULAR_EXPRESSION "calibration_degenerate_check: OK" TIMEOUT 600)
