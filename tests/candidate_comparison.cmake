# Round 3 candidate comparison and audition (MG-497..MG-511). Included from tests/CMakeLists.txt. Qt-free checks link
# only mg_core and run in every preset including core-only; the Qt panel tests live in tests/gui (glob).

# MG-497: candidate browser - every stored candidate once with record fields, status from durable decisions, independent
# filter oracle for every facet value and combinations, reopen identical, zero writes, damaged event error, 500 timing.
add_executable(candidate_browser_check core_standalone/candidate_browser_check.cpp)
target_link_libraries(candidate_browser_check PRIVATE mg_core)
mg_apply_flags(candidate_browser_check)
add_test(NAME core.candidate_browser COMMAND candidate_browser_check)
set_tests_properties(core.candidate_browser PROPERTIES PASS_REGULAR_EXPRESSION "candidate_browser_check: OK" TIMEOUT 300)
