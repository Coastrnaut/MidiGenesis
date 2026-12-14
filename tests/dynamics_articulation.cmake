# MG-1064 (the refactor plan F18-b): velocity curve, staccato/legato articulation and the independent articulation oracle.
# Qt-free; links only mg_core. Included from tests/CMakeLists.txt.

mg_test_program(mg_core_tests dynamics_articulation_check core_standalone/dynamics_articulation_check.cpp)
target_link_libraries(dynamics_articulation_check PRIVATE mg_core)
mg_apply_flags(dynamics_articulation_check)
add_test(NAME core.dynamics_articulation COMMAND mg_core_tests dynamics_articulation_check)
set_tests_properties(core.dynamics_articulation PROPERTIES PASS_REGULAR_EXPRESSION "dynamics_articulation_check: OK" TIMEOUT 300)
