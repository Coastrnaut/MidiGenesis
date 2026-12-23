# MG-624 Refused plan retention. Included from tests/CMakeLists.txt. The Qt-free check links only mg_core and
# runs in every preset including core-only; the archive test uses the real SQLite store; the GUI test (tests/gui glob)
# opens a song workspace folder; the workspace test runs serially and the view test runs beside others.

# Refused text kept beside its reasons, person-only local repair, no resend (scripted mock providers only).
mg_test_program(mg_core_tests refused_plan_check core_standalone/refused_plan_check.cpp)
target_link_libraries(refused_plan_check PRIVATE mg_core)
mg_apply_flags(refused_plan_check)
add_test(NAME core.refused_plan COMMAND mg_core_tests refused_plan_check)
set_tests_properties(core.refused_plan PROPERTIES PASS_REGULAR_EXPRESSION "refused_plan_check: OK" TIMEOUT 300)

# MG-1961: the announced fix of a refused plan is staged for review; the song and the attempt are unchanged.
mg_test_program(mg_core_tests refused_plan_fix_check core_standalone/refused_plan_fix_check.cpp)
target_link_libraries(refused_plan_fix_check PRIVATE mg_core)
mg_apply_flags(refused_plan_fix_check)
add_test(NAME ai.refused_plan_fix_staged COMMAND mg_core_tests refused_plan_fix_check)
set_tests_properties(ai.refused_plan_fix_staged PROPERTIES PASS_REGULAR_EXPRESSION "refused_plan_fix_check: OK" TIMEOUT 300)

# MG-1980: a repair request records the rejected turn it answers; the attempt view lists every rejected turn.
mg_test_program(mg_core_tests repair_turn_record_check core_standalone/repair_turn_record_check.cpp)
target_link_libraries(repair_turn_record_check PRIVATE mg_core)
mg_apply_flags(repair_turn_record_check)
add_test(NAME ai.repair_turn_record COMMAND mg_core_tests repair_turn_record_check)
set_tests_properties(ai.repair_turn_record PROPERTIES PASS_REGULAR_EXPRESSION "repair_turn_record_check: OK" TIMEOUT 300)

if(MIDIGENESIS_BUILD_QT)
    # Portable archives leave local-only drafts out by default; local backups keep them.
    mg_add_qtest(mg_qt_tests test_refused_plan_archive workspace_qt/test_refused_plan_archive.cpp)
    target_link_libraries(test_refused_plan_archive PRIVATE mg_workspace_qt)
    set_tests_properties(test_refused_plan_archive PROPERTIES RUN_SERIAL TRUE TIMEOUT 300)
    if(TEST test_refused_plan_view)
        set_tests_properties(test_refused_plan_view PROPERTIES TIMEOUT 300)
    endif()
endif()
