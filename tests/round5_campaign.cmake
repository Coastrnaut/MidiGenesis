# Round 5 provider batch campaigns (MG-633). Included from tests/CMakeLists.txt. The Qt-free check links only mg_core
# and runs in every preset including core-only; every provider is a scripted mock (isMock true), never a model.

mg_test_program(mg_core_tests batch_campaign_check core_standalone/batch_campaign_check.cpp)
target_link_libraries(batch_campaign_check PRIVATE mg_core)
mg_apply_flags(batch_campaign_check)
add_test(NAME core.batch_campaign COMMAND mg_core_tests batch_campaign_check)
set_tests_properties(core.batch_campaign PROPERTIES PASS_REGULAR_EXPRESSION "batch_campaign_check: OK" TIMEOUT 300)
