# MG-668 (R6-007) adherence instrument. Included from tests/CMakeLists.txt. Both checks are Qt-free and run in every
# preset including core-only. core.r6_adherence_planted: planted tempo, key, section-count and chord mismatches on the
# frozen R6-004 fixture main-01 each fail on exactly their own field; the realised key is notes-only.
# mcp.r6_evaluate_adherence: the read-only MCP tool evaluate.adherence with the new `plan` input (links mg_mcp).
# cli.r6_studio_adherence lives in tests/cli/CMakeLists.txt.
mg_test_program(mg_core_tests r6_adherence_planted_check core_standalone/r6_adherence_planted_check.cpp)
target_link_libraries(r6_adherence_planted_check PRIVATE mg_core)
mg_apply_flags(r6_adherence_planted_check)
add_test(NAME core.r6_adherence_planted COMMAND mg_core_tests r6_adherence_planted_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(core.r6_adherence_planted PROPERTIES PASS_REGULAR_EXPRESSION "r6_adherence_planted_check: OK" TIMEOUT 300)

mg_test_program(mg_core_tests r6_evaluate_adherence_check core_standalone/r6_evaluate_adherence_check.cpp)
target_link_libraries(r6_evaluate_adherence_check PRIVATE mg_mcp)
mg_apply_flags(r6_evaluate_adherence_check)
add_test(NAME mcp.r6_evaluate_adherence COMMAND mg_core_tests r6_evaluate_adherence_check "${PROJECT_SOURCE_DIR}")
set_tests_properties(mcp.r6_evaluate_adherence PROPERTIES PASS_REGULAR_EXPRESSION "r6_evaluate_adherence_check: OK" TIMEOUT 300)
