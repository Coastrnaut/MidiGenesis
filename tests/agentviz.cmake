# Studio 2.0 agent contribution visualization (MG-467..MG-481). Included from tests/CMakeLists.txt. Qt-free checks link only
# mg_core and run in every preset including core-only; the Qt panel tests live in tests/gui (globbed).

# MG-467: role catalog (20 contracts, capability oracle, four statuses from stored tasks, sources, zero writes).
mg_test_program(mg_core_tests agentviz_role_catalog_check core_standalone/agentviz_role_catalog_check.cpp)
target_link_libraries(agentviz_role_catalog_check PRIVATE mg_core)
mg_apply_flags(agentviz_role_catalog_check)
add_test(NAME core.agentviz_role_catalog COMMAND mg_core_tests agentviz_role_catalog_check)
set_tests_properties(core.agentviz_role_catalog PROPERTIES PASS_REGULAR_EXPRESSION "agentviz_role_catalog_check: OK" TIMEOUT 300)

# MG-468: role task cards (fields from stored rows, ledger model, unknown usage, mock labelled, zero writes).
mg_test_program(mg_core_tests agentviz_task_cards_check core_standalone/agentviz_task_cards_check.cpp)
target_link_libraries(agentviz_task_cards_check PRIVATE mg_core)
mg_apply_flags(agentviz_task_cards_check)
add_test(NAME core.agentviz_task_cards COMMAND mg_core_tests agentviz_task_cards_check)
set_tests_properties(core.agentviz_task_cards PROPERTIES PASS_REGULAR_EXPRESSION "agentviz_task_cards_check: OK" TIMEOUT 300)

# MG-469: progress map (statuses from stored tasks and approval moves, independent oracle, no percent, zero writes).
mg_test_program(mg_core_tests agentviz_progress_map_check core_standalone/agentviz_progress_map_check.cpp)
target_link_libraries(agentviz_progress_map_check PRIVATE mg_core)
mg_apply_flags(agentviz_progress_map_check)
add_test(NAME core.agentviz_progress_map COMMAND mg_core_tests agentviz_progress_map_check)
set_tests_properties(core.agentviz_progress_map PROPERTIES PASS_REGULAR_EXPRESSION "agentviz_progress_map_check: OK" TIMEOUT 300)

# MG-470: timeline task events (every-pixel hit oracle, exact region scopes, unknown tracks refused, zero writes).
mg_test_program(mg_core_tests agentviz_timeline_events_check core_standalone/agentviz_timeline_events_check.cpp)
target_link_libraries(agentviz_timeline_events_check PRIVATE mg_core)
mg_apply_flags(agentviz_timeline_events_check)
add_test(NAME core.agentviz_timeline_events COMMAND mg_core_tests agentviz_timeline_events_check)
set_tests_properties(core.agentviz_timeline_events PROPERTIES PASS_REGULAR_EXPRESSION "agentviz_timeline_events_check: OK" TIMEOUT 300)

# MG-471: provenance badges (every kind from stored records; mock and replay never a model; zero writes).
mg_test_program(mg_core_tests agentviz_provenance_badges_check core_standalone/agentviz_provenance_badges_check.cpp)
target_link_libraries(agentviz_provenance_badges_check PRIVATE mg_core)
mg_apply_flags(agentviz_provenance_badges_check)
add_test(NAME core.agentviz_provenance_badges COMMAND mg_core_tests agentviz_provenance_badges_check)
set_tests_properties(core.agentviz_provenance_badges PROPERTIES PASS_REGULAR_EXPRESSION "agentviz_provenance_badges_check: OK" TIMEOUT 300)
