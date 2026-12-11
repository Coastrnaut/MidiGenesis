# Round 5 scripted journeys (MG-641). Included from tests/CMakeLists.txt. Every journey uses labelled SCRIPTED MOCK
# providers only (no network, no provider, no spend) and compares its record with a committed oracle under
# tests/fixtures/round5_journeys/oracles (regenerate: see specs/641-mg-641-round-5-scripted-journeys/quickstart.md).

# Qt-free journeys (every preset, including core-only): song with a mocked Claude, refused local plan repaired by the
# person, provider failure with announced offline fallback, scripted MCP client, album sequencing and export.
mg_test_program(mg_core_tests round5_journeys_check core_standalone/round5_journeys_check.cpp)
target_link_libraries(round5_journeys_check PRIVATE mg_mcp)
mg_apply_flags(round5_journeys_check)
# MG-1199: run through the temp_leak stamp runner (tests/cmake/MidiGenesisParamTests.cmake)
mg_test_stamp_command(core.round5_journeys _mg_stamped_cmd mg_core_tests round5_journeys_check "${MG_FIXTURE_DIR}/round5_journeys"
         --actual-dir "${CMAKE_CURRENT_BINARY_DIR}/round5_journeys_actual")
add_test(NAME core.round5_journeys COMMAND ${_mg_stamped_cmd})
set_tests_properties(core.round5_journeys PROPERTIES PASS_REGULAR_EXPRESSION "round5_journeys_check: OK journeys=5" TIMEOUT 300)

# Build-independent oracle checker (labels, stages, numbering, privacy, canonical form) and its negative self-test.
mg_r7_converted_test(
    NAME "docs.round5_journey_oracles*"
    PROGRAM round5_journey_oracles RUNNER mg_core_tests
    SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/scripts/round5_journey_oracles.cpp"
    SUBJECT_HEADERS
    SUBJECT_LIBS
    ALLOW_INCLUDES
    ALLOW_LINKS
    FIXTURES "${MG_FIXTURE_DIR}/round5_journeys/oracles"
    OLD_HARNESS tests/scripts/round5_journey_oracles.py)
add_test(NAME docs.round5_journey_oracles COMMAND mg_core_tests round5_journey_oracles "${MG_FIXTURE_DIR}/round5_journeys")
set_tests_properties(docs.round5_journey_oracles PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "round5 journey oracles: OK journeys=6 stages=8")
add_test(NAME docs.round5_journey_oracles_negative COMMAND mg_core_tests round5_journey_oracles "${MG_FIXTURE_DIR}/round5_journeys" --self-test)
set_tests_properties(docs.round5_journey_oracles_negative PROPERTIES TIMEOUT 120 PASS_REGULAR_EXPRESSION "round5 journey oracles selftest: all [0-9]+ defects detected")

if(MIDIGENESIS_BUILD_QT AND TARGET midigenesis_ws)
    # Process journey: album sequencing and export through the real midigenesis_ws executable and SQLite store.
    mg_r7_converted_test(
        NAME workspace.round5_cli_journey
        PROGRAM round5_cli_journey RUNNER mg_core_tests
        SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/scripts/round5_cli_journey.cpp"
        SUBJECT_HEADERS
        SUBJECT_LIBS mg_ws_cli mg_workspace_qt
        ALLOW_INCLUDES
        ALLOW_LINKS
        FIXTURES "${MG_FIXTURE_DIR}/round5_journeys/oracles" "${MG_FIXTURE_DIR}/album"
        OLD_HARNESS tests/scripts/round5_cli_journey.py)
    add_test(NAME workspace.round5_cli_journey
        COMMAND mg_core_tests round5_cli_journey
                $<TARGET_FILE:midigenesis_ws> "${MG_FIXTURE_DIR}/round5_journeys" "${CMAKE_CURRENT_BINARY_DIR}/round5_cli_journey_work")
    set_tests_properties(workspace.round5_cli_journey PROPERTIES PASS_REGULAR_EXPRESSION "round5_cli_journey: OK" RUN_SERIAL TRUE TIMEOUT 300
        ENVIRONMENT "PATH=${MG_QT_BIN_DIR}${MG_TEST_PATH_SEP}$ENV{PATH};QT_PLUGIN_PATH=${MG_QT_BIN_DIR}/../plugins")
endif()
