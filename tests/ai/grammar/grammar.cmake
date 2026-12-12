# MG-1254: optional grammar-constrained MGL decoding (CTest ai.grammar_decoding). Included by tests/CMakeLists.txt.
# Mock backends only; 0 real sends; 0 USD.
set(_mg1254_dir "${CMAKE_CURRENT_SOURCE_DIR}/ai/grammar")
mg_test_program(mg_core_tests grammar_decoding_check "${_mg1254_dir}/grammar_decoding_check.cpp")
target_link_libraries(grammar_decoding_check PRIVATE mg_core)
mg_apply_flags(grammar_decoding_check)

add_test(NAME ai.grammar_decoding COMMAND mg_core_tests grammar_decoding_check)
set_tests_properties(ai.grammar_decoding PROPERTIES PASS_REGULAR_EXPRESSION "grammar_decoding_check: OK" TIMEOUT 120 LABELS ai)
