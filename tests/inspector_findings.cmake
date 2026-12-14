# MG-1055 (the refactor plan F13-b): inspector findings (hanging note with an unapplied repair preview, golden findings JSON;
# intentionally empty sections; advisory register clashes; selection filter). Qt-free; src/shell is part of mg_core.
# Included from tests/CMakeLists.txt.

mg_test_program(mg_core_tests inspector_findings_check core_standalone/inspector_findings_check.cpp)
target_link_libraries(inspector_findings_check PRIVATE mg_core)
mg_apply_flags(inspector_findings_check)
add_test(NAME core.inspector_findings
    COMMAND mg_core_tests inspector_findings_check all "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/inspector_findings/hanging_note.findings.json")
set_tests_properties(core.inspector_findings PROPERTIES PASS_REGULAR_EXPRESSION "inspector_findings_check: OK" TIMEOUT 300)
