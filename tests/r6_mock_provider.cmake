# Round 6 fault-injection decorator over the scripted mock provider (MG-656, R6-032). Included from tests/CMakeLists.txt.
# core.r6_mock_provider: Qt-free, every preset; each fault class on a fixed schedule over authored replies
# (tests/r6/mock_llm), error/latency/cost records, mock labels (planted negatives), schedule refusals, factory.
mg_test_program(mg_core_tests r6_mock_provider_check core_standalone/r6_mock_provider_check.cpp)
target_link_libraries(r6_mock_provider_check PRIVATE mg_core)
mg_apply_flags(r6_mock_provider_check)
add_test(NAME core.r6_mock_provider COMMAND mg_core_tests r6_mock_provider_check "${CMAKE_CURRENT_SOURCE_DIR}/r6/mock_llm")
set_tests_properties(core.r6_mock_provider PROPERTIES PASS_REGULAR_EXPRESSION "r6_mock_provider_check: OK")
