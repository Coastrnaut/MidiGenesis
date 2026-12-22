# MG-3348 core.screen_alerts: originality alerts (midigenesis/analysis/screen_alerts.h) on planted melodies. Qt-free;
# runs in every preset including core-only. Included from tests/CMakeLists.txt.
mg_test_program(mg_core_tests screen_alerts_check core_standalone/screen_alerts_check.cpp)
target_link_libraries(screen_alerts_check PRIVATE mg_core)
mg_apply_flags(screen_alerts_check)
add_test(NAME core.screen_alerts COMMAND mg_core_tests screen_alerts_check)
set_tests_properties(core.screen_alerts PROPERTIES PASS_REGULAR_EXPRESSION "screen_alerts_check: OK" TIMEOUT 300)
