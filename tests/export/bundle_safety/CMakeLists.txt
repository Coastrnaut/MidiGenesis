# MG-1041 (Round 8 F11-5): bundle staging, replace consent, safe names and repeat-export byte identity. Included from
# tests/CMakeLists.txt (CMAKE_CURRENT_SOURCE_DIR is tests/). The check runs inside mg_core_tests (mg_core only) and
# compares every outcome with the hand-typed expected.txt. bundle_interrupted_cases.cpp (amendment 001) starts this same
# program again as a child and ends it in the middle of a replace.
set(MG_BUNDLE_SAFETY "${CMAKE_CURRENT_SOURCE_DIR}/export/bundle_safety")
mg_test_program(mg_core_tests bundle_safety_check "${MG_BUNDLE_SAFETY}/bundle_safety_check.cpp"
    "${MG_BUNDLE_SAFETY}/bundle_interrupted_cases.cpp")
target_link_libraries(bundle_safety_check PRIVATE mg_core mg_test_harness)
mg_apply_flags(bundle_safety_check)
if(WIN32)
    target_link_libraries(bundle_safety_check PRIVATE advapi32)  # read-only parent case (deny ACE)
endif()
add_test(NAME export.bundle_safety COMMAND mg_core_tests bundle_safety_check "${MG_BUNDLE_SAFETY}/expected.txt"
    "${CMAKE_CURRENT_BINARY_DIR}/export_bundle_safety")
# Judged by its exit code (non-zero on any outcome that differs from expected.txt), so no test-honesty reason is needed.
set_tests_properties(export.bundle_safety PROPERTIES TIMEOUT 300)
