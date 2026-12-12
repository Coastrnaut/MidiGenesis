# MG-1227: statistics-only content scope for role tools (CTest ai.content_scope). Included by tests/CMakeLists.txt, so
# CMAKE_CURRENT_SOURCE_DIR is tests/. Recording and scripted mock providers only; no key read; 0 real sends; 0 USD.
set(_mg1227_dir "${CMAKE_CURRENT_SOURCE_DIR}/ai/scope")
mg_test_program(mg_core_tests content_scope_check "${_mg1227_dir}/content_scope_check.cpp")
target_link_libraries(content_scope_check PRIVATE mg_mcp mg_core)
mg_apply_flags(content_scope_check)

add_test(NAME ai.content_scope COMMAND mg_core_tests content_scope_check)
set_tests_properties(ai.content_scope PROPERTIES PASS_REGULAR_EXPRESSION "content_scope_check: OK" TIMEOUT 120 LABELS ai)
