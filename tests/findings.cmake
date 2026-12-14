# MG-1054 (the refactor plan F13-a): finding record, location format and actual-event checks (key, tempo, metre, register/role,
# form, pitch) on hand-built songs. Qt-free; links only mg_core. Included from tests/CMakeLists.txt.

mg_test_program(mg_core_tests findings_check core_standalone/findings_check.cpp)
target_link_libraries(findings_check PRIVATE mg_core)
mg_apply_flags(findings_check)
add_test(NAME core.findings COMMAND mg_core_tests findings_check)
set_tests_properties(core.findings PROPERTIES PASS_REGULAR_EXPRESSION "findings_check: OK" TIMEOUT 300)
