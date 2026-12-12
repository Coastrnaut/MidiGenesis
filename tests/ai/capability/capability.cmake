# MG-1155: provider capability fingerprint (CTest ai.capability_fingerprint). Included by tests/CMakeLists.txt, so
# CMAKE_CURRENT_SOURCE_DIR is tests/. Mock providers and mock metadata only; no key read; 0 USD.
set(_mg1155_dir "${CMAKE_CURRENT_SOURCE_DIR}/ai/capability")
mg_test_program(mg_core_tests capability_fingerprint_check "${_mg1155_dir}/capability_fingerprint_check.cpp")
target_link_libraries(capability_fingerprint_check PRIVATE mg_core)
mg_apply_flags(capability_fingerprint_check)

add_test(NAME ai.capability_fingerprint COMMAND mg_core_tests capability_fingerprint_check "${_mg1155_dir}/fixtures")
set_tests_properties(ai.capability_fingerprint PROPERTIES PASS_REGULAR_EXPRESSION "capability_fingerprint: OK" TIMEOUT 120
    LABELS ai)
