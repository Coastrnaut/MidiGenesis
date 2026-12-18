# A/B player checks without Qt: link only mg_core and run in every preset including core-only.

# MG-1384: a fair pair - both stored job records hold the same seed, track, bars and starting version, the same request
# gives the same notes again, unequal or missing records are named, refusals store nothing, the song stays unchanged.
mg_test_program(mg_core_tests fair_ab_check core_standalone/fair_ab_check.cpp)
target_link_libraries(fair_ab_check PRIVATE mg_core)
mg_apply_flags(fair_ab_check)
add_test(NAME cli.candidate.fair_ab_seed_lock COMMAND mg_core_tests fair_ab_check)
set_tests_properties(cli.candidate.fair_ab_seed_lock PROPERTIES PASS_REGULAR_EXPRESSION "fair_ab_check: OK" TIMEOUT 300)

# MG-3560: the fair-pair settings that listen to the other tracks; one case per label that fails before and passes after.
mg_test_program(mg_core_tests fair_listen_check core_standalone/fair_listen_check.cpp)
target_link_libraries(fair_listen_check PRIVATE mg_core)
mg_apply_flags(fair_listen_check)
add_test(NAME core.fair_listen COMMAND mg_core_tests fair_listen_check)
set_tests_properties(core.fair_listen PROPERTIES PASS_REGULAR_EXPRESSION "fair_listen_check: OK" TIMEOUT 300)
