# MG-1065 (the refactor plan F18-c): 7/8 2+2+3 additive drum pattern unit, additive accent groove and the meter-mismatch refusal
# (no 4/4 fallback). Qt-free; links only mg_core. Included from tests/CMakeLists.txt.

mg_test_program(mg_core_tests additive_meter_check core_standalone/additive_meter_check.cpp)
target_link_libraries(additive_meter_check PRIVATE mg_core)
mg_apply_flags(additive_meter_check)
add_test(NAME core.additive_meter COMMAND mg_core_tests additive_meter_check)
set_tests_properties(core.additive_meter PROPERTIES PASS_REGULAR_EXPRESSION "additive_meter_check: OK" TIMEOUT 300)
