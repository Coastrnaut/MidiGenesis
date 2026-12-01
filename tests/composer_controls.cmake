# Round 3 AI composer workspace controls (MG-462..MG-466). Included from tests/CMakeLists.txt. Qt-free checks link only
# mg_core and run in every preset including core-only; the Qt panel tests live in tests/gui (globbed).

# MG-462: offline fallback choice (offer matrix, read-only listing, person-only choice, blocked unknown outcomes,
# candidates unchanged, nothing sent).
add_executable(offline_fallback_check core_standalone/offline_fallback_check.cpp)
target_link_libraries(offline_fallback_check PRIVATE mg_core)
mg_apply_flags(offline_fallback_check)
add_test(NAME core.offline_fallback COMMAND offline_fallback_check)
set_tests_properties(core.offline_fallback PROPERTIES PASS_REGULAR_EXPRESSION "offline_fallback_check: OK" TIMEOUT 300)
