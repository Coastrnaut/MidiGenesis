# Brief adherence product routes (research mismatch item 11a; MG-084 prompt adherence, MG-271 structure adherence).
# Included from tests/CMakeLists.txt. The Qt-free check links mg_mcp (and through it only mg_core) and runs in every
# preset including core-only: brief parser, adherence document and the read-only MCP tool evaluate.adherence. The CLI
# check drives the offline `midigenesis adherence` verb on a generated song (JSON and MGL briefs, refusals, exit codes).

mg_test_program(mg_core_tests brief_adherence_check core_standalone/brief_adherence_check.cpp)
target_link_libraries(brief_adherence_check PRIVATE mg_mcp)
mg_apply_flags(brief_adherence_check)
add_test(NAME core.brief_adherence COMMAND mg_core_tests brief_adherence_check)
set_tests_properties(core.brief_adherence PROPERTIES PASS_REGULAR_EXPRESSION "brief_adherence_check: OK" TIMEOUT 300)

# MG-3519: every key surface says "cannot be estimated" for an empty, a drums-only and a flat (chromatic) song; a
# pitched song keeps its defined key.
mg_test_program(mg_core_tests key_not_estimable_check core_standalone/key_not_estimable_check.cpp)
target_link_libraries(key_not_estimable_check PRIVATE mg_core)
mg_apply_flags(key_not_estimable_check)
add_test(NAME core.key_not_estimable COMMAND mg_core_tests key_not_estimable_check)
set_tests_properties(core.key_not_estimable PROPERTIES PASS_REGULAR_EXPRESSION "key_not_estimable_check: OK" TIMEOUT 300)

mg_r7_converted_test(
    NAME cli.adherence
    PROGRAM adherence_cli_check RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/scripts/adherence_cli_check.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS mg_core
    ALLOW_INCLUDES
    ALLOW_LINKS
    OLD_HARNESS tests/scripts/adherence_cli_check.py)
add_test(NAME cli.adherence
    COMMAND mg_core_tests adherence_cli_check
            $<TARGET_FILE:midigenesis> "${CMAKE_CURRENT_BINARY_DIR}/adherence_cli")
set_tests_properties(cli.adherence PROPERTIES PASS_REGULAR_EXPRESSION "adherence_cli_check: OK" TIMEOUT 300)
