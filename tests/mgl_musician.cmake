# MG-2238: a plan recognised by its content, diagnostics that quote the offending text, and fixes that keep the text
# outside their edits. Qt-free. AC-3 (the role table) waits for a ruling and is not registered here.
mg_test_program(mg_core_tests mgl_musician_check core_standalone/mgl_musician_check.cpp)
target_link_libraries(mgl_musician_check PRIVATE mg_core)
mg_apply_flags(mgl_musician_check)
add_test(NAME backlog.cap_0597.ac01_recognise_mgl_plan_by_content COMMAND mg_core_tests mgl_musician_check recognise "${PROJECT_SOURCE_DIR}/tests/fixtures/mgl/mg2238")
add_test(NAME backlog.cap_0597.ac02_diagnostics_quote_offending_text COMMAND mg_core_tests mgl_musician_check quote "${PROJECT_SOURCE_DIR}/tests/fixtures/mgl/mg2238")
add_test(NAME backlog.cap_0597.ac04_apply_fix_in_range_and_undo COMMAND mg_core_tests mgl_musician_check range)
set_tests_properties(backlog.cap_0597.ac01_recognise_mgl_plan_by_content backlog.cap_0597.ac02_diagnostics_quote_offending_text
                     backlog.cap_0597.ac04_apply_fix_in_range_and_undo PROPERTIES PASS_REGULAR_EXPRESSION "mgl_musician_check: OK" TIMEOUT 300)
