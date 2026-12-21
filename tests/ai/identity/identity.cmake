# MG-1228: provider call identity records (CTest ai.call_identity). Included by tests/CMakeLists.txt, so
# CMAKE_CURRENT_SOURCE_DIR is tests/. A dispatch spy and mock providers only; a planted weights file in the build tree;
# no key read; 0 real sends; 0 USD.
set(_mg1228_dir "${CMAKE_CURRENT_SOURCE_DIR}/ai/identity")
mg_test_program(mg_core_tests call_identity_check "${_mg1228_dir}/call_identity_check.cpp")
target_link_libraries(call_identity_check PRIVATE mg_core)
mg_apply_flags(call_identity_check)

add_test(NAME ai.call_identity COMMAND mg_core_tests call_identity_check "${CMAKE_CURRENT_BINARY_DIR}/ai_call_identity")
set_tests_properties(ai.call_identity PROPERTIES PASS_REGULAR_EXPRESSION "call_identity_check: OK" TIMEOUT 120 LABELS ai)

# MG-1693: the context length in the call identity record (schema 2; schema 1 still read). Mock providers only; 0 real
# sends; 0 USD.
mg_test_program(mg_core_tests context_length_check "${_mg1228_dir}/context_length_check.cpp")
target_link_libraries(context_length_check PRIVATE mg_core)
mg_apply_flags(context_length_check)
add_test(NAME ai.call_identity_context_length COMMAND mg_core_tests context_length_check "${CMAKE_CURRENT_BINARY_DIR}/ai_call_identity_context")
set_tests_properties(ai.call_identity_context_length PROPERTIES PASS_REGULAR_EXPRESSION "context_length_check: OK" TIMEOUT 120 LABELS ai)
