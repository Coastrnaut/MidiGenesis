# Round 5 MG-625 prompt kit in the product. Included from tests/CMakeLists.txt. The Qt-free checks link only mg_core
# and run in every preset including core-only (scripted mock providers only); the Qt body test is picked up by the
# tests/qt glob; the A/B protocol checker is a build-independent docs check.

# Versioned catalogue with pinned hashes, strict rendering, critic diff checker, album/judge builders, melody chords.
mg_test_program(mg_core_tests prompt_kit_check core_standalone/prompt_kit_check.cpp)
target_link_libraries(prompt_kit_check PRIVATE mg_core)
mg_apply_flags(prompt_kit_check)
add_test(NAME core.prompt_kit COMMAND mg_core_tests prompt_kit_check)
set_tests_properties(core.prompt_kit PROPERTIES PASS_REGULAR_EXPRESSION "prompt_kit_check: OK" TIMEOUT 300)

# The kit plan prompt in the MG-593 planner: lint report in the repair turn (mocked), v1 reproduction, kit enforcement.
mg_test_program(mg_core_tests prompt_kit_plan_check core_standalone/prompt_kit_plan_check.cpp)
target_link_libraries(prompt_kit_plan_check PRIVATE mg_core)
mg_apply_flags(prompt_kit_plan_check)
add_test(NAME core.prompt_kit_plan COMMAND mg_core_tests prompt_kit_plan_check)
set_tests_properties(core.prompt_kit_plan PROPERTIES PASS_REGULAR_EXPRESSION "prompt_kit_plan_check: OK" TIMEOUT 300)

if(Python3_FOUND)
    # The 6-brief plan-quality A/B protocol is defined (not run) before any benefit is claimed; negative self-test.
    add_test(NAME docs.prompt_kit_ab_mg625 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/prompt_kit_ab_check.py")
    set_tests_properties(docs.prompt_kit_ab_mg625 PROPERTIES TIMEOUT 120
        PASS_REGULAR_EXPRESSION "prompt kit A/B MG-625: 6 briefs, 2 arms, 2 providers, 3 seeds, [0-9]+ metrics, [0-9]+ pinned prompts, 0 defects")
    add_test(NAME docs.prompt_kit_ab_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/prompt_kit_ab_check.py" --self-test)
    set_tests_properties(docs.prompt_kit_ab_negative PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "self-test: [0-9]+/[0-9]+ mutations detected")
endif()
