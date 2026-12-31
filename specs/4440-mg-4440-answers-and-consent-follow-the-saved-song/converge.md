# Converge: MG-4440

From reading, 2026-12-23. The code, the tests and each planted fault passed the compiler's syntax check only. Nothing is built or run, so every
task and checklist box is open and no row below counts as passed.

| Item | Code | Test |
|---|---|---|
| FR-001 | src/gui/ai_new_song_window.cpp:132, 150 | tests/gui/test_saved_song_keeps_answers.cpp:236, 412; tests/core_standalone/workspace_service_check.cpp |
| FR-002, SC-001 | src/gui/ai_verb_panel.cpp:648 | tests/gui/test_saved_song_keeps_answers.cpp:236, 261, 311 |
| FR-003, SC-003 | src/gui/ai_new_song_window.cpp:158 | tests/gui/test_saved_song_keeps_answers.cpp:332, 364 |
| FR-004 | src/gui/ai_new_song_window.cpp:114, 158 | tests/gui/test_saved_song_keeps_answers.cpp:332 |
| FR-005 | src/gui/ai_new_song_window.cpp:152 | tests/gui/test_saved_song_keeps_answers.cpp:389 |
| FR-006, SC-004 | no path of the change writes to the folder | tests/gui/test_saved_song_keeps_answers.cpp:412 |
| FR-007, SC-002 | src/gui/ai_verb_panel.cpp:184; src/gui/stored_answers_window.cpp:70, 90 | tests/gui/test_saved_song_keeps_answers.cpp:432; tests/qt/test_stored_answers.cpp:109 |
| FR-008 | src/qt/stored_answers.cpp:47, 62 | tests/qt/test_stored_answers.cpp:45, 91, 73 |
| FR-009 | src/qt/stored_answers.cpp:47 (opens files for reading only) | tests/gui/test_saved_song_keeps_answers.cpp:470 |
| FR-010 | src/gui/stored_answers_window.cpp:32, 46 | tests/gui/test_saved_song_keeps_answers.cpp:494; tests/qt/test_stored_answers.cpp:119 |
| FR-011 | src/gui/stored_answers_window.cpp:22, 42 | tests/gui/test_saved_song_keeps_answers.cpp:515 |
| FR-012 | not touched by the change | test_claude_cli_studio_route, test_verb_api_route_follows_limits |
| FR-013 | docs/guides/privacy-security.md:297 | tests/gui/test_saved_song_keeps_answers.cpp:553 |

## Open

- The build, the tests and each planted fault once.
- The brief part of the window files its calls as "create" too, so the list can't tell them from songs.
