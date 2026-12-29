# MG-1228: provider call identity records (CTest ai.call_identity). Included by tests/CMakeLists.txt, so
# CMAKE_CURRENT_SOURCE_DIR is tests/. A dispatch spy and mock providers only; a planted weights file in the build tree;
# no key read; 0 real sends; 0 USD. T018 (FR-011): the program starts itself twice at once on one log (two programs).
set(_mg1228_dir "${CMAKE_CURRENT_SOURCE_DIR}/ai/identity")
mg_test_program(mg_core_tests call_identity_check "${_mg1228_dir}/call_identity_check.cpp")
target_link_libraries(call_identity_check PRIVATE mg_core)
mg_apply_flags(call_identity_check)

add_test(NAME ai.call_identity COMMAND mg_core_tests call_identity_check "${CMAKE_CURRENT_BINARY_DIR}/ai_call_identity")
set_tests_properties(ai.call_identity PROPERTIES PASS_REGULAR_EXPRESSION "call_identity_check: OK" TIMEOUT 120 LABELS ai)
# MG-1367 AC-5 (CAP-0081): the call record names the sampling parameters, the weights checksum and the server version; the
# same check under the ledger's test name, in a work folder of its own.
add_test(NAME backlog.cap_0081.ac05_record_sampling_parameter_local_runt COMMAND mg_core_tests call_identity_check
         "${CMAKE_CURRENT_BINARY_DIR}/ai_call_identity_cap0081")
set_tests_properties(backlog.cap_0081.ac05_record_sampling_parameter_local_runt PROPERTIES PASS_REGULAR_EXPRESSION "call_identity_check: OK"
    TIMEOUT 120 LABELS ai)

# MG-1693: the context length in the call identity record (schema 2; schema 1 still read). Mock providers only; 0 real
# sends; 0 USD.
mg_test_program(mg_core_tests context_length_check "${_mg1228_dir}/context_length_check.cpp")
target_link_libraries(context_length_check PRIVATE mg_core)
mg_apply_flags(context_length_check)
add_test(NAME ai.call_identity_context_length COMMAND mg_core_tests context_length_check "${CMAKE_CURRENT_BINARY_DIR}/ai_call_identity_context")
set_tests_properties(ai.call_identity_context_length PROPERTIES PASS_REGULAR_EXPRESSION "context_length_check: OK" TIMEOUT 120 LABELS ai)
