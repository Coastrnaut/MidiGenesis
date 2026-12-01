# Round 3 AI composer workspace - plan editing and review (MG-452..MG-456). Included from tests/CMakeLists.txt. Qt-free
# checks link only mg_core and run in every preset including core-only; the Qt panel tests live in tests/gui.

# MG-452: plan editing - validation matrix, preview oracle (bar ranges, estimate, default plan graph, disabled kinds with
# inherited prerequisites), durable save/stale/reject/alternative/start, person-only and read-only refusals, reopen,
# damaged revisions, no versions/sessions/attempts from editing, 64-section preview timing.
add_executable(plan_editing_check core_standalone/plan_editing_check.cpp)
target_link_libraries(plan_editing_check PRIVATE mg_core)
mg_apply_flags(plan_editing_check)
add_test(NAME core.plan_editing COMMAND plan_editing_check)
set_tests_properties(core.plan_editing PROPERTIES PASS_REGULAR_EXPRESSION "plan_editing_check: OK" TIMEOUT 300)
