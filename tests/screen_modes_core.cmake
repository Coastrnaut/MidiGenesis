# Screen modes (MG-1241..MG-1245): Qt-free checks of the originality screen report builder on synthetic material
# (tests/core_standalone/screen_modes_check.cpp), one CTest case per feature. Included from tests/CMakeLists.txt.
mg_test_program(mg_core_tests screen_modes_check core_standalone/screen_modes_check.cpp)
target_link_libraries(screen_modes_check PRIVATE mg_core)
mg_apply_flags(screen_modes_check)
foreach(_case all_voice weighted shared_run passage qd_reference)
    add_test(NAME core.screen_${_case} COMMAND mg_core_tests screen_modes_check ${_case})
    set_tests_properties(core.screen_${_case} PROPERTIES PASS_REGULAR_EXPRESSION "screen_modes_check ${_case}: OK" TIMEOUT 300)
endforeach()
# MG-2633 AC-1: the all_voice screen locates the planted inner voice and states the tolerance (Qt-free).
add_test(NAME backlog.r8_360.ac01 COMMAND mg_core_tests screen_modes_check inner_voice_locate)
set_tests_properties(backlog.r8_360.ac01 PROPERTIES PASS_REGULAR_EXPRESSION "screen_modes_check inner_voice_locate: OK" TIMEOUT 300)
