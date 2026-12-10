# Per-area test list: evolution (Round 8 MG-1109). Included by tests/CMakeLists.txt with include(), so
# CMAKE_CURRENT_SOURCE_DIR is tests/ and CMAKE_CURRENT_BINARY_DIR is the tests build directory.

# MG-1109: the scoped paid request builder (modes S, S_nolock, W; T_S and T_W goldens; bench repair-text equality).
# Qt-free and offline: two synthetic dev briefs, no provider, no transport.
mg_test_program(mg_core_tests scoped_request_test evolution/scoped_request_test.cpp)
target_link_libraries(scoped_request_test PRIVATE mg_core)
mg_apply_flags(scoped_request_test)
add_test(NAME evolution.scoped_request COMMAND mg_core_tests scoped_request_test "${PROJECT_SOURCE_DIR}")
set_tests_properties(evolution.scoped_request PROPERTIES PASS_REGULAR_EXPRESSION "scoped_request_test: OK" TIMEOUT 120)
