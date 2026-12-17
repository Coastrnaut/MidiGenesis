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
# MG-3608: audibility proof cells, verdicts and receipts (synthetic signals and recorded floor readings).
mg_test_program(mg_core_tests audibility_check "${CMAKE_CURRENT_LIST_DIR}/audibility_check.cpp")
target_link_libraries(audibility_check PRIVATE mg_core)
mg_apply_flags(audibility_check)
foreach(_au_case organ_plateau plateau_after_window recorded_floor receipt_stable new_lows tail_window key_cells)
    add_test(NAME analysis.audibility_${_au_case} COMMAND mg_core_tests audibility_check ${_au_case})
    set_tests_properties(analysis.audibility_${_au_case} PROPERTIES PASS_REGULAR_EXPRESSION "audibility_check ${_au_case}: OK" TIMEOUT 300)
endforeach()
# MG-3657: the song factory judge, read-back metrics and likeness (synthetic songs, planted failures per guard).
mg_test_program(mg_core_tests factory_judge_check "${CMAKE_CURRENT_LIST_DIR}/factory_judge_check.cpp")
target_link_libraries(factory_judge_check PRIVATE mg_core)
mg_apply_flags(factory_judge_check)
foreach(_fj_case guards readback likeness rulesets facts)
    add_test(NAME analysis.factory_judge_${_fj_case} COMMAND mg_core_tests factory_judge_check ${_fj_case})
    set_tests_properties(analysis.factory_judge_${_fj_case} PROPERTIES PASS_REGULAR_EXPRESSION "factory_judge_check ${_fj_case}: OK" TIMEOUT 300)
endforeach()
# MG-3671: unisons, answers and the bend reset guard on planted inputs.
mg_test_program(mg_core_tests factory_extra_check "${CMAKE_CURRENT_LIST_DIR}/factory_extra_check.cpp")
target_link_libraries(factory_extra_check PRIVATE mg_core)
mg_apply_flags(factory_extra_check)
foreach(_fx_case bend unisons answers)
    add_test(NAME analysis.factory_extra_${_fx_case} COMMAND mg_core_tests factory_extra_check ${_fx_case})
    set_tests_properties(analysis.factory_extra_${_fx_case} PROPERTIES PASS_REGULAR_EXPRESSION "factory_extra_check ${_fx_case}: OK" TIMEOUT 300)
endforeach()
