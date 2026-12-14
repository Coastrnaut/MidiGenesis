# Studio 2.0 agent visualization controls (MG-477..MG-481). Included from tests/CMakeLists.txt. Qt-free checks link only
# mg_core and run in every preset including core-only; the Qt panel tests live in tests/gui.

# MG-477: agent filters - records from every session, OR within / AND across facets, brute-force oracle for visible
# records and every facet count, provider labels (unconfigured profiles named), nothing written, 512-record timing.
mg_test_program(mg_core_tests agent_filters_check core_standalone/agent_filters_check.cpp)
target_link_libraries(agent_filters_check PRIVATE mg_core)
mg_apply_flags(agent_filters_check)
add_test(NAME core.agent_filters COMMAND mg_core_tests agent_filters_check)
set_tests_properties(core.agent_filters PROPERTIES PASS_REGULAR_EXPRESSION "agent_filters_check: OK" TIMEOUT 300)

# MG-478: task queue controls - skip preview oracle for every task, move oracle sweep (nearest pending neighbour,
# dependency order kept), durable moves (reload, readiness order, event), retry matrix (uncertain needs the charge
# acknowledgement), person-only, stale, closed session, read-only store, no attempts or versions, 512-task view timing.
mg_test_program(mg_core_tests queue_controls_check core_standalone/queue_controls_check.cpp)
target_link_libraries(queue_controls_check PRIVATE mg_core)
mg_apply_flags(queue_controls_check)
add_test(NAME core.queue_controls COMMAND mg_core_tests queue_controls_check)
set_tests_properties(core.queue_controls PROPERTIES PASS_REGULAR_EXPRESSION "queue_controls_check: OK" TIMEOUT 300)

# MG-479: per-role configuration - invalid-configuration table, MG-486 consent matrix, versioned person-only saves
# (stale, identical, read-only), routing table / other roles / tasks unchanged by saving, apply through the MG-461
# handoff (consent and session budget rechecked, only unfinished tasks switched, request budget recorded), missing
# profile refused, no attempts or versions.
mg_test_program(mg_core_tests role_configuration_check core_standalone/role_configuration_check.cpp)
target_link_libraries(role_configuration_check PRIVATE mg_core)
mg_apply_flags(role_configuration_check)
add_test(NAME core.role_configuration COMMAND mg_core_tests role_configuration_check)
set_tests_properties(core.role_configuration PROPERTIES PASS_REGULAR_EXPRESSION "role_configuration_check: OK" TIMEOUT 300)

# MG-480: reviewer dashboard - unresolved findings reproduced by measuring the head again, counts equal their id lists,
# coverage per section from review tasks on the branch only (current, older version, pending, failed, none), kept
# critique rounds no longer measured listed as no longer flagged, unknown metrics apart, no score or taste wording,
# empty song, nothing written.
mg_test_program(mg_core_tests reviewer_dashboard_check core_standalone/reviewer_dashboard_check.cpp)
target_link_libraries(reviewer_dashboard_check PRIVATE mg_core)
mg_apply_flags(reviewer_dashboard_check)
add_test(NAME core.reviewer_dashboard COMMAND mg_core_tests reviewer_dashboard_check)
set_tests_properties(core.reviewer_dashboard PROPERTIES PASS_REGULAR_EXPRESSION "reviewer_dashboard_check: OK" TIMEOUT 300)

# MG-481: visualization integration gate - one seeded session (four roles with scripted candidates, a recorded conflict,
# a failed and retried task, a queue move, a skip, a role configuration applied through the handoff, two tasks running
# at close) mapped by every merged view before and after a restart; history = before + the restart transitions; every
# contribution backed by a durable record; read-only reopen writes nothing; no provider attempt.
mg_test_program(mg_core_tests visualization_integration_check core_standalone/visualization_integration_check.cpp)
target_link_libraries(visualization_integration_check PRIVATE mg_core)
mg_apply_flags(visualization_integration_check)
add_test(NAME core.visualization_integration COMMAND mg_core_tests visualization_integration_check)
set_tests_properties(core.visualization_integration PROPERTIES PASS_REGULAR_EXPRESSION "visualization_integration_check: OK" TIMEOUT 300)
# The GUI side of the gate opens a real SQLite workspace file (tests/gui glob adds the target).
if(TARGET test_visualization_integration)
    target_link_libraries(test_visualization_integration PRIVATE mg_workspace_qt Qt6::Sql)
endif()
# MG-481: the Roles dock test starts Studio 2.0 and classic windows.
if(TARGET test_role_views_dock)
    set_tests_properties(test_role_views_dock PROPERTIES RESOURCE_LOCK qt-offscreen TIMEOUT 180)
endif()
