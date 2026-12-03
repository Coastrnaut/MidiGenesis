# Round 5 MG-628 songwriter guide in role prompts. Included from tests/CMakeLists.txt. The Qt-free check links only
# mg_core and runs in every preset including core-only (recording mock providers only); the A/B protocol checker is a
# build-independent docs check.

# Composed planner prompt pins (v1/v2 unchanged, v3 guide), role prompts v1/v2, excerpts, avoid list, size budgets.
mg_test_program(mg_core_tests songwriter_guide_check core_standalone/songwriter_guide_check.cpp)
target_link_libraries(songwriter_guide_check PRIVATE mg_core)
mg_apply_flags(songwriter_guide_check)
add_test(NAME core.songwriter_guide COMMAND mg_core_tests songwriter_guide_check)
set_tests_properties(core.songwriter_guide PROPERTIES PASS_REGULAR_EXPRESSION "songwriter_guide_check: OK" TIMEOUT 300)

if(Python3_FOUND)
    # The plan-quality A/B (v2 control vs v3 guide) is defined, not run; owner-capped runs listed; negative self-test.
    add_test(NAME docs.songwriter_guide_ab_mg628 COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/songwriter_guide_ab_check.py")
    set_tests_properties(docs.songwriter_guide_ab_mg628 PROPERTIES TIMEOUT 120
        PASS_REGULAR_EXPRESSION "songwriter guide A/B MG-628: 6 briefs, 2 arms, 2 providers, 3 seeds, [0-9]+ metrics, [0-9]+ pinned prompts, [0-9]+ capped runs, 0 defects")
    add_test(NAME docs.songwriter_guide_ab_negative COMMAND ${Python3_EXECUTABLE} -I "${PROJECT_SOURCE_DIR}/scripts/songwriter_guide_ab_check.py" --self-test)
    set_tests_properties(docs.songwriter_guide_ab_negative PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "self-test: [0-9]+/[0-9]+ mutations detected")
endif()
