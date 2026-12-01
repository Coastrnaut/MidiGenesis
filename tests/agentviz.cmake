# Round 3 agent contribution visualization (MG-467..MG-481). Included from tests/CMakeLists.txt. Qt-free checks link only
# mg_core and run in every preset including core-only; the Qt panel tests live in tests/gui (globbed).

# MG-467: role catalog (20 contracts, capability oracle, four statuses from stored tasks, sources, zero writes).
add_executable(agentviz_role_catalog_check core_standalone/agentviz_role_catalog_check.cpp)
target_link_libraries(agentviz_role_catalog_check PRIVATE mg_core)
mg_apply_flags(agentviz_role_catalog_check)
add_test(NAME core.agentviz_role_catalog COMMAND agentviz_role_catalog_check)
set_tests_properties(core.agentviz_role_catalog PROPERTIES PASS_REGULAR_EXPRESSION "agentviz_role_catalog_check: OK" TIMEOUT 300)

# MG-468: role task cards (fields from stored rows, ledger model, unknown usage, mock labelled, zero writes).
add_executable(agentviz_task_cards_check core_standalone/agentviz_task_cards_check.cpp)
target_link_libraries(agentviz_task_cards_check PRIVATE mg_core)
mg_apply_flags(agentviz_task_cards_check)
add_test(NAME core.agentviz_task_cards COMMAND agentviz_task_cards_check)
set_tests_properties(core.agentviz_task_cards PROPERTIES PASS_REGULAR_EXPRESSION "agentviz_task_cards_check: OK" TIMEOUT 300)
