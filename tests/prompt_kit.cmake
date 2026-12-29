# MG-625 Prompt kit in the product. Included from tests/CMakeLists.txt. The Qt-free checks link only mg_core
# and run in every preset including core-only (scripted mock providers only); the Qt body test is picked up by the
# tests/qt glob; the A/B protocol checker is a mg_repo_check subcommand.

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

# The A/B protocol check docs.prompt_kit_ab_mg625 is not a CTest since 2026-12-15 (owner decision 96). By hand:
# mg_repo_check prompt-kit-ab.

# MG-1196: the S5a system text and facts of the prompt kit equal the full-song runner's at commit 3190b5597 on the dev
# fixture songs (research ruling 165 part 2a); the reference helper source and its sha256 table live in
# tests/fixtures/orchestration/s5a/.
mg_test_program(mg_core_tests s5a_reference_check core_standalone/s5a_reference_check.cpp)
target_link_libraries(s5a_reference_check PRIVATE mg_core)
mg_apply_flags(s5a_reference_check)
add_test(NAME core.s5a_reference COMMAND mg_core_tests s5a_reference_check check "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/mgl/genres"
         "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/orchestration/s5a/reference-3190b5597.tsv")
set_tests_properties(core.s5a_reference PROPERTIES PASS_REGULAR_EXPRESSION "s5a_reference_check: OK" TIMEOUT 300)

# MG-1273: the repair and upfront rule arms of an E29-style planner comparison (scripted mocks only).
mg_test_program(mg_core_tests plan_rule_arms_check core_standalone/plan_rule_arms_check.cpp)
target_link_libraries(plan_rule_arms_check PRIVATE mg_core)
mg_apply_flags(plan_rule_arms_check)
add_test(NAME core.plan_rule_arms COMMAND mg_core_tests plan_rule_arms_check)
set_tests_properties(core.plan_rule_arms PROPERTIES PASS_REGULAR_EXPRESSION "plan_rule_arms_check: OK" TIMEOUT 300)

# MG-3836: another shared plan prompt version changes no request of the plan-rule arms and of a factory batch.
mg_test_program(mg_core_tests plan_prompt_version_check core_standalone/plan_prompt_version_check.cpp)
target_link_libraries(plan_prompt_version_check PRIVATE mg_core)
mg_apply_flags(plan_prompt_version_check)
add_test(NAME core.plan_prompt_version_pinned COMMAND mg_core_tests plan_prompt_version_check)
set_tests_properties(core.plan_prompt_version_pinned PROPERTIES PASS_REGULAR_EXPRESSION "plan_prompt_version_check: OK" TIMEOUT 300)

# MG-3829: core.prompt_voicing_text. The newest texts for the AI no longer say that VOICING changes nothing; older versions keep their hash.
mg_test_program(mg_core_tests prompt_voicing_text_check core_standalone/prompt_voicing_text_check.cpp)
target_link_libraries(prompt_voicing_text_check PRIVATE mg_core)
mg_apply_flags(prompt_voicing_text_check)
add_test(NAME core.prompt_voicing_text COMMAND mg_core_tests prompt_voicing_text_check)
set_tests_properties(core.prompt_voicing_text PROPERTIES PASS_REGULAR_EXPRESSION "prompt_voicing_text_check: OK" TIMEOUT 300)

# MG-3950: core.prompt_directives_text. The newest texts for the AI say that FOLLOW HARMONY, VARIATION, DEVELOPMENT and ENERGY a TO b change
# the notes, and a small plan built with and without each of them shows it.
mg_test_program(mg_core_tests prompt_directives_text_check core_standalone/prompt_directives_text_check.cpp)
target_link_libraries(prompt_directives_text_check PRIVATE mg_core)
mg_apply_flags(prompt_directives_text_check)
add_test(NAME core.prompt_directives_text COMMAND mg_core_tests prompt_directives_text_check)
set_tests_properties(core.prompt_directives_text PROPERTIES PASS_REGULAR_EXPRESSION "prompt_directives_text_check: OK" TIMEOUT 300)
