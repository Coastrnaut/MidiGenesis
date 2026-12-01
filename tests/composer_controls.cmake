# Round 3 AI composer workspace controls (MG-462..MG-466). Included from tests/CMakeLists.txt. Qt-free checks link only
# mg_core and run in every preset including core-only; the Qt panel tests live in tests/gui (globbed).

# MG-462: offline fallback choice (offer matrix, read-only listing, person-only choice, blocked unknown outcomes,
# candidates unchanged, nothing sent).
add_executable(offline_fallback_check core_standalone/offline_fallback_check.cpp)
target_link_libraries(offline_fallback_check PRIVATE mg_core)
mg_apply_flags(offline_fallback_check)
add_test(NAME core.offline_fallback COMMAND offline_fallback_check)
set_tests_properties(core.offline_fallback PROPERTIES PASS_REGULAR_EXPRESSION "offline_fallback_check: OK" TIMEOUT 300)

# MG-463: cost and token view (attempt rows and caps vs an independent oracle, unknown never zero, provider switch adds
# up, renewal periods, read-only).
add_executable(cost_token_view_check core_standalone/cost_token_view_check.cpp)
target_link_libraries(cost_token_view_check PRIVATE mg_core)
mg_apply_flags(cost_token_view_check)
add_test(NAME core.cost_token_view COMMAND cost_token_view_check)
set_tests_properties(core.cost_token_view PROPERTIES PASS_REGULAR_EXPRESSION "cost_token_view_check: OK" TIMEOUT 300)
