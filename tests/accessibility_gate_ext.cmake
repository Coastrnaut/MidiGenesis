# MG-2787 (specs/2787-mg-2787-extends-mg-541-accessibility-gate): the MG-541 gate extended. Qt-free part: AC-1 canvas
# text contrast over the piano roll draw list (with a planted passed-state variant) and the reading-order and
# accessibility-tree rules the Qt scans apply (backlog.r8_514.ac02..ac04 live in tests/qt/CMakeLists.txt).
mg_test_program(mg_core_tests a11y_gate_ext_check core_standalone/a11y_gate_ext_check.cpp)
target_link_libraries(a11y_gate_ext_check PRIVATE mg_core)
mg_apply_flags(a11y_gate_ext_check)
add_test(NAME backlog.r8_514.ac01 COMMAND mg_core_tests a11y_gate_ext_check ac01)
add_test(NAME backlog.r8_514.ac01_planted COMMAND mg_core_tests a11y_gate_ext_check ac01-planted)
add_test(NAME backlog.r8_514.rules COMMAND mg_core_tests a11y_gate_ext_check rules)
set_tests_properties(backlog.r8_514.ac01 PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "a11y_gate_ext_check: OK ac01 \\(")
set_tests_properties(backlog.r8_514.ac01_planted PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "a11y_gate_ext_check: OK planted ac01 \\(passed state caught")
set_tests_properties(backlog.r8_514.rules PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "a11y_gate_ext_check: OK rules \\(")

# MG-2430 (specs/2430-mg-2430-extends-mg-308-accessibility-research): the wording of the AI change announcement, with
# a planted MG-308 passed-state variant (backlog.r8_157.ac01 and _planted live in tests/qt/CMakeLists.txt).
mg_test_program(mg_core_tests ai_change_announcement_check core_standalone/ai_change_announcement_check.cpp)
target_link_libraries(ai_change_announcement_check PRIVATE mg_core)
mg_apply_flags(ai_change_announcement_check)
add_test(NAME backlog.r8_157.wording COMMAND mg_core_tests ai_change_announcement_check wording)
add_test(NAME backlog.r8_157.wording_planted COMMAND mg_core_tests ai_change_announcement_check wording-planted)
set_tests_properties(backlog.r8_157.wording PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "ai_change_announcement_check: OK wording \\(")
set_tests_properties(backlog.r8_157.wording_planted PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "ai_change_announcement_check: OK planted wording \\(passed state caught")
