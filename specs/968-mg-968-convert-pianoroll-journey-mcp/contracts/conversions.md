# Contract: command lines and pass lines after conversion

| CTest | New COMMAND | Pass condition (unchanged) |
|---|---|---|
| core.pianoroll_drums_oracle | `mg_core_tests pianoroll_drums_oracle $<TARGET_FILE:mg_core_tests> --program pianoroll_drums_check` | `drums oracle: 384 values compared, 0 mismatches`, TIMEOUT 300 |
| core.pianoroll_keyboard_oracle | `mg_core_tests pianoroll_keyboard_oracle $<TARGET_FILE:mg_core_tests> --program pianoroll_keyboard_check` | `keyboard oracle: 768 values compared, 0 mismatches`, TIMEOUT 300 |
| docs.round5_journey_oracles | `mg_core_tests round5_journey_oracles <src>/tests/fixtures/round5_journeys` | `round5 journey oracles: OK journeys=6 stages=8`, TIMEOUT 120 |
| docs.round5_journey_oracles_negative | same + `--self-test` | `round5 journey oracles selftest: all [0-9]+ defects detected`, TIMEOUT 120 |
| workspace.round5_cli_journey | `mg_core_tests round5_cli_journey <ws> <fixtures> <work>` | `round5_cli_journey: OK`, RUN_SERIAL, TIMEOUT 300, ENVIRONMENT PATH/QT_PLUGIN_PATH |
| mcp.end_to_end | `mg_core_tests mcp_end_to_end $<TARGET_FILE:midigenesis_mcp>` | `mcp_end_to_end: OK`, TIMEOUT 300 |
| mcp.stdio_interactive | `mg_core_tests mcp_interactive_check $<TARGET_FILE:midigenesis_mcp>` | `mcp_interactive: OK` |
| mcp.adversarial_fixture_fresh (new) | `${CMAKE_COMMAND} -DROOT=<src> -DWORK=<bin>/adversarial_fixture_fresh -P tests/scripts/mcp_adversarial_fixture.cmake` | `adversarial fixture fresh: OK lines=<n>`, TIMEOUT 60 |

The journey checker takes the fixture folder as an argument where the old script located it from its own path; the
argument is the only command-line difference besides the interpreter.
Generator usage: `cmake -DOUT=<file> -P tests/scripts/mcp_adversarial_fixture.cmake` writes the fixture (developer mode).
