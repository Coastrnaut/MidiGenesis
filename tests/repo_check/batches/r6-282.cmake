# Batch plan item 282 (MG-857): release tools, the offline probe and the release readiness gate; parity record
# tests/repo_check/parity/r6-282.json. The old registrations lived in tests/regression/CMakeLists.txt,
# tests/online_offer.cmake and tests/governance/CMakeLists.txt; names, pass expressions, conditions and timeouts are
# kept. The full offline release regression is cmake/release_regression.cmake (opt-in, was scripts/release_regression.ps1).
# A literal "(" is written [(]: a backslash escape does not survive the mg_add_repo_check argument list (a group
# parenthesis stays as it is).

# MG-297: offline probe self-test: a seeded loopback child is detected, a quiet control is clean and the proxy sink
# counts an attempt (was scripts/offline_probe.py selftest). The observer reads the Windows connection tables
# (tools/repo_check/checks/offline_probe_os_windows.cpp); elsewhere it reports "observer unavailable" (exit 2).
mg_add_repo_check(NAME governance.offline_probe_selftest CHECK offline-probe ARGS selftest
    PASS_REGULAR_EXPRESSION "offline_probe selftest: OK")
set_tests_properties(governance.offline_probe_selftest PROPERTIES TIMEOUT 120)
# The former tests/scripts/test_offline_probe.py: classification, scrubbing and verdict cases, the seeded and quiet
# children under watch, exit-code expectations and the proxy sink (tests/repo_check/r6-282/offline_probe_driver.cmake).
add_test(NAME governance.offline_probe_negative
    COMMAND ${CMAKE_COMMAND}
        "-DEXE=$<TARGET_FILE:mg_repo_check>"
        "-DROOT=${PROJECT_SOURCE_DIR}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/repo_check/r6-282/offline_probe_driver.cmake")
set_tests_properties(governance.offline_probe_negative PROPERTIES TIMEOUT 300
    PASS_REGULAR_EXPRESSION "test_offline_probe: OK")
set_property(GLOBAL APPEND PROPERTY MG_REPO_CHECK_REGISTRATIONS "governance.offline_probe_negative\toffline-probe")
if(Python3_FOUND AND MIDIGENESIS_BUILD_QT AND TARGET midigenesis_studio AND TARGET midigenesis_mcp)
    # Offline smoke of the built (unpackaged) CLI, MCP server and studio under the endpoint observer; the MCP step runs
    # `mg_core_tests mcp_end_to_end` (converted from tests/scripts/mcp_end_to_end.py by MG-968; the Python3_FOUND
    # condition is kept so the test list stays as before).
    mg_add_repo_check(NAME release.offline_smoke CHECK offline-probe
        ARGS smoke --origin build-tree --cli $<TARGET_FILE:midigenesis> --mcp $<TARGET_FILE:midigenesis_mcp>
             --studio $<TARGET_FILE:midigenesis_studio> --core-tests $<TARGET_FILE:mg_core_tests>
             --qt-bin "${MG_QT_BIN_DIR}" --out "${CMAKE_CURRENT_BINARY_DIR}/offline_smoke_$<CONFIG>.json"
        PASS_REGULAR_EXPRESSION "offline smoke: OFFLINE")
endif()
if(TARGET midigenesis_mcp)
    # MG-3079 (addition to MG-184, R-IDEA-23204): the MCP end-to-end exchange under the listener rule (any listener,
    # loopback included, is a violation), a planted loopback listener that must be flagged only with the rule and a
    # loopback client that must stay clean. Loopback test sockets only; the observer reads the Windows connection tables,
    # so it is registered on every platform and listed in tests/windows_only.cmake (disabled off Windows).
    mg_add_repo_check(NAME backlog.r_idea_23204.ac01 CHECK offline-probe
        ARGS mcp-listeners --core-tests $<TARGET_FILE:mg_core_tests> --mcp $<TARGET_FILE:midigenesis_mcp>
        PASS_REGULAR_EXPRESSION "mcp listeners: NONE")
endif()
if(MIDIGENESIS_BUILD_QT AND Python3_FOUND AND TARGET midigenesis_studio)
    # MG-585: the launched studio with the AI offer pending (not accepted) opens no outbound connection. Registered on
    # every platform so the batch keeps its test names; listed in tests/windows_only.cmake (disabled off Windows).
    mg_add_repo_check(NAME release.offline_pre_acceptance CHECK offline-probe
        ARGS pre-acceptance --studio $<TARGET_FILE:midigenesis_studio> --qt-bin "${MG_QT_BIN_DIR}"
             --out "${CMAKE_CURRENT_BINARY_DIR}/offline_pre_acceptance_$<CONFIG>.json"
        PASS_REGULAR_EXPRESSION "pre-acceptance: NO OUTBOUND CONNECTION")
    # MG-1198: it starts the real studio program offscreen, which reads the person's real settings store. The QtTest
    # programs no longer touch that store (each has its own, tests/support/mg_test_main.h), so RESOURCE_LOCK
    # qt-offscreen now keeps it apart only from studio.startup_workspace (tests/qt/CMakeLists.txt), which starts the
    # studio too. Its connection watch follows the studio's own process tree, which no other test joins.
    set_tests_properties(release.offline_pre_acceptance PROPERTIES RESOURCE_LOCK qt-offscreen)
endif()

# MG-571: release readiness gate (was scripts/release_readiness.py). The negative test is the former
# tests/scripts/test_release_readiness.py (planted cases on synthetic temp repositories); the live verify prints one
# status per area, lists owner-pending items and keeps the release on HOLD; only integrity errors fail.
mg_add_repo_check(NAME governance.release_readiness_negative CHECK release-readiness ARGS --self-test
    PASS_REGULAR_EXPRESSION "release-readiness self-test: OK")
set_tests_properties(governance.release_readiness_negative PROPERTIES TIMEOUT 600)
mg_add_repo_check(NAME governance.release_readiness CHECK release-readiness ARGS verify
    PASS_REGULAR_EXPRESSION "release readiness integrity: OK[\r\n]+release readiness: (go|pending|no-go). release: HOLD [(]OD-4[)]")
