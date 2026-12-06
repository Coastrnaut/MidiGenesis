# MG-671 (R6-012) recurrence ceilings and guards on campaigns. Included from tests/CMakeLists.txt. Both checks are
# Qt-free. core.r6_recurrence_ceiling: the exact-recurrence measure, the ceiling verdict, theme parsing and the
# configuration hashes (midigenesis/evolution/campaign_guards.h). core.r6_campaign_guards: seeded plain and staged
# campaigns with a ceiling, guard on and off. cli.r6_campaign_guard_flag lives in tests/cli/CMakeLists.txt.
mg_test_program(mg_core_tests r6_recurrence_ceiling_check core_standalone/r6_recurrence_ceiling_check.cpp)
target_link_libraries(r6_recurrence_ceiling_check PRIVATE mg_core)
mg_apply_flags(r6_recurrence_ceiling_check)
add_test(NAME core.r6_recurrence_ceiling COMMAND mg_core_tests r6_recurrence_ceiling_check)
set_tests_properties(core.r6_recurrence_ceiling PROPERTIES PASS_REGULAR_EXPRESSION "r6_recurrence_ceiling_check: OK" TIMEOUT 300)

mg_test_program(mg_core_tests r6_campaign_guards_check core_standalone/r6_campaign_guards_check.cpp)
target_link_libraries(r6_campaign_guards_check PRIVATE mg_core)
mg_apply_flags(r6_campaign_guards_check)
add_test(NAME core.r6_campaign_guards COMMAND mg_core_tests r6_campaign_guards_check "${CMAKE_CURRENT_BINARY_DIR}/r6_campaign_guards_work")
set_tests_properties(core.r6_campaign_guards PROPERTIES PASS_REGULAR_EXPRESSION "r6_campaign_guards_check: OK" TIMEOUT 600)
