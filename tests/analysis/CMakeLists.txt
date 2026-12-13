# Tests of the analysis code that stand on their own. Qt-free.
# MG-3056: how long a part sounds, rests or plays shortened notes. Written and compiled, not run.
mg_test_program(mg_core_tests playing_report_check "${CMAKE_CURRENT_LIST_DIR}/playing_report_check.cpp")
target_link_libraries(playing_report_check PRIVATE mg_core)
mg_apply_flags(playing_report_check)
add_test(NAME analysis.playing_report COMMAND mg_core_tests playing_report_check playing_report)
set_tests_properties(analysis.playing_report PROPERTIES PASS_REGULAR_EXPRESSION "playing_report_check playing_report: OK" TIMEOUT 300)
# MG-2999: pedal, gate and overlap are counted. Written and compiled, not run.
add_test(NAME analysis.playing_articulation COMMAND mg_core_tests playing_report_check playing_articulation)
set_tests_properties(analysis.playing_articulation PROPERTIES PASS_REGULAR_EXPRESSION "playing_report_check playing_articulation: OK" TIMEOUT 300)
