# AI-first documentation and learning (MG-603 first-run guided tour). Included from tests/CMakeLists.txt. The Qt-free
# check links only mg_core and runs in every preset including core-only.

# MG-603: guided tour rules (steps, per-user state codec, offer and transition rules, step navigation).
mg_test_program(mg_core_tests shell_guided_tour_check core_standalone/shell_guided_tour_check.cpp)
target_link_libraries(shell_guided_tour_check PRIVATE mg_core)
mg_apply_flags(shell_guided_tour_check)
add_test(NAME core.shell_guided_tour COMMAND mg_core_tests shell_guided_tour_check)
set_tests_properties(core.shell_guided_tour PROPERTIES PASS_REGULAR_EXPRESSION "shell_guided_tour_check: OK" TIMEOUT 300)

# MG-603: the tour window starts studio windows (offscreen); RESOURCE_LOCK qt-offscreen like the other studio suites (MG-1197).
if(TEST test_guided_tour)
    set_tests_properties(test_guided_tour PROPERTIES RESOURCE_LOCK qt-offscreen TIMEOUT 300)
endif()
