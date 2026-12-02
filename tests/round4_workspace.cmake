# Round 4 workspace reorganization: Review hub (MG-600), Settings consolidation (MG-601), Simple and Professional levels
# (MG-602). Included from tests/CMakeLists.txt. Qt-free checks link only mg_core and run in every preset.

# MG-600: Review hub table and the route of every catalogue item homed on Review (at most 2 steps).
add_executable(shell_review_hub_check core_standalone/shell_review_hub_check.cpp)
target_link_libraries(shell_review_hub_check PRIVATE mg_core)
mg_apply_flags(shell_review_hub_check)
add_test(NAME core.shell_review_hub COMMAND shell_review_hub_check "${PROJECT_SOURCE_DIR}/docs/round4/ux/ia-catalogue.json")
set_tests_properties(core.shell_review_hub PROPERTIES PASS_REGULAR_EXPRESSION "shell_review_hub_check: OK" TIMEOUT 300)

# MG-600: the Review hub in a Studio 2.0 window (offscreen); serial like the other studio suites.
if(TEST test_review_hub)
    target_compile_definitions(test_review_hub PRIVATE MG_DOCS_DIR="${PROJECT_SOURCE_DIR}/docs")
    set_tests_properties(test_review_hub PROPERTIES RUN_SERIAL TRUE TIMEOUT 300)
endif()
