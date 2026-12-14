# MG-1056 (the refactor plan G3, POP-01): hook candidates from the three slot engines and their checks on actual notes (MG-1054
# findings). Qt-free; links only mg_core. Included from tests/CMakeLists.txt.

mg_test_program(mg_core_tests hook_checks_check core_standalone/hook_checks_check.cpp)
target_link_libraries(hook_checks_check PRIVATE mg_core)
mg_apply_flags(hook_checks_check)
add_test(NAME core.hook_checks COMMAND mg_core_tests hook_checks_check)
set_tests_properties(core.hook_checks PROPERTIES PASS_REGULAR_EXPRESSION "hook_checks_check: OK" TIMEOUT 300)
