# MG-1057 (the refactor plan F13-b): a repair of one finding is refused inside protected scope (lock rule of every versioned
# change, event-diff scope check). Qt-free; src/shell is part of mg_core. Included from tests/CMakeLists.txt.

mg_test_program(mg_core_tests findings_repair_check core_standalone/findings_repair_check.cpp)
target_link_libraries(findings_repair_check PRIVATE mg_core)
mg_apply_flags(findings_repair_check)
add_test(NAME core.findings_repair COMMAND mg_core_tests findings_repair_check)
set_tests_properties(core.findings_repair PROPERTIES PASS_REGULAR_EXPRESSION "findings_repair_check: OK" TIMEOUT 300)
# MG-3779: the audition plan of one finding (repaired copy, start and last bar, refusals), the same driver's audition case.
add_test(NAME core.finding_audition_plan COMMAND mg_core_tests findings_repair_check audition)
set_tests_properties(core.finding_audition_plan PROPERTIES PASS_REGULAR_EXPRESSION "findings_repair_check: OK" TIMEOUT 300)
