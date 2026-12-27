# Converge: MG-1557 (2026-12-24)

Code read on feat/group-5-midi-export at 92af56082b: first look by the group 5 agent (step 5); the counting converge is another agent's.
Test runs: C:/GIT/MidiGenesis-tmp/group-logs/g5/t2.log (backlog.cap_0181.ac01_engine_seed_sensitivity_reported Passed, test #952;
cli.group5_midi_export_e2e Passed) and group-logs/g5/mg1557-t005.log (the hand-run catalog line). Plant (plants-results.txt line 22):
planted-MG-1557-rhythm-only-note-off turns backlog.cap_0181.ac01 red. Outcome: gaps listed.

Way in (the user's way): `midigenesis catalog <engine id>`: src/cli/main.cpp:3956 -> cmdCatalog :1721 -> :1747 prints `seed_note=` ->
src/generators/catalog.cpp:1037 seedIndependenceNote -> :1047-1048 the new text (pitch sequence :1016-1023). MCP tool generator.describe
(src/mcp/tools/generator_tools.cpp:546, handler :269) -> :307 the same function. Nothing is stored (display text only), so no seven-field block.
The spec's "what is there" lines are older than this commit: the test is now registered at tests/generators/CMakeLists.txt:327 (not 304-305)
and the CLI line is main.cpp:1747 (not 1701).
Test file: tests/core_standalone/seed_note_check.cpp, registered as backlog.cap_0181.ac01_engine_seed_sensitivity_reported
(tests/generators/CMakeLists.txt:327).

| Item | (a) Way in, file:line | (b) Registered test, assertion | (c) Result |
|---|---|---|---|
| FR-001 same pitch sequence, different notes -> the new note | catalog command and generator.describe -> catalog.cpp:1047-1048 | backlog.cap_0181.ac01 seed_note_check.cpp:115-119 (planted toy_rhythm_only: notes differ, pitches equal, note starts "seed leaves the pitches unchanged (measured") | met |
| FR-002 every other note unchanged word for word | catalog.cpp:1038-1046, :1050 | seed_note_check.cpp:49 (declared), :55 (unknown), :59 (measured independent), :67 (limited), :69 (empty), :122 (toy equals the old rule); cli.generate_song_switches (tests/cli/CMakeLists.txt:949) generate_song_switches.cmake:88-91 on the command line | met |
| FR-003 the test fails on the ledger's failure case | test only | seed_note_check.cpp:120 (test-local old rule :32 gives the empty note); plant rhythm-only-note-off red | met |
| FR-004 the command line prints the new note | main.cpp:1747 | cli.group5_midi_export_e2e (tests/cli/CMakeLists.txt:634) step 7, group5_midi_export_e2e.cmake:103-106 (`catalog rg_metric_displacement` must print it) | met |
| FR-004 the MCP description carries it | generator_tools.cpp:307 | no registered test checks the new text through generator.describe (tests/unit/test_mcp_generators.cpp:147, registered by the unit glob at tests/qt/CMakeLists.txt:17, checks only "seed-independent") | gap: MCP output of the new text not tested |
| SC-001 planted rhythm-only engine gets the note; today's rule caught | as FR-001, FR-003 | seed_note_check.cpp:119-120 | met |
| SC-002 only rhythm-only built-in engines change, each listed | catalog.cpp:1047 | seed_note_check.cpp:61-64 (prints "rhythm-only seed: <id>" and checks the note), :65 (limited suffix) | met; the list is printed, not compared with a fixed list |
| US1/AS1 | as FR-001 | as FR-001 | met |
| US1/AS2 built-in engine whose seed moves pitches: empty note | catalog.cpp:1050 | seed_note_check.cpp:69 | met |
| US1/AS3 measured seed-independent note unchanged | catalog.cpp:1044-1045 | seed_note_check.cpp:59, :91 | met |
| US1/AS4 command line on a rhythm-only engine | as FR-004 | as FR-004 (a built-in engine is rhythm-only, so the CLI output is claimed and tested) | met |
| US1/AS5 planted copy of the whole-note rule fails | test only | seed_note_check.cpp:120 | met |
| Edge: both pitch and rhythm change -> empty | catalog.cpp:1050 | seed_note_check.cpp:69 | met |
| Edge: only velocity or length changes | catalog.cpp:1016-1023 (pitch sequence ignores them) | not tested: the toy engine moves only starts | gap |
| Edge: several tracks, every pitched track equal | catalog.cpp:1016-1023 compares the one note list an engine run returns | not tested | gap: no case with several pitched tracks |
| Constitution: Qt-free, offline | catalog.cpp is mg_core | governance.qt_free_core guard of the gate | met |

T006 (this converge) stays open for the counting agent.
