# Converge: MG-4436 (a network mode that was not chosen is not shown as Offline)

Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/mg4436/ (compile checks). The tests have not run yet; the boxes in tasks.md stay open until a log exists.
Nothing is missing, nothing contradicts the spec. The run that ends because hosts were changed (last row of the spec's table) has no test of its
own; the change is one condition, src/gui/mainwindow.cpp:534.

Tests without a file name are in tests/gui/test_unchosen_network_mode.cpp.

| Item | Met by | Test |
|---|---|---|
| FR-001, US1/AC1, AC2 | src/gui/panels.cpp:570, :892 | listSaysNotChosenYet |
| FR-002 | src/gui/panels.cpp:570 (no entry) | listSaysNotChosenYet; tooltipsNameTheBatchThatGoesOn |
| FR-003, US2/AC1, AC2, SC-002 | src/gui/panels.cpp:572 | firstPickIsStoredAndShown (3 rows), pickStoresOffline |
| FR-004, US1/AC3, SC-001 | src/gui/panels.cpp:595, :970, :982, :1276; src/qt/netpolicy.cpp:129; src/gui/ai_connection.cpp:226; src/gui/mainwindow.cpp:534 | messagesNameNoMode; tests/gui/test_studio.cpp modelManagerNoNetworkAndGating |
| FR-005, US1/AC4, SC-003 | no condition of a send is changed | listSaysNotChosenYet, notesWhileUnchosen, firstPickIsStoredAndShown; tests/gui/test_offline_stops_claude_code.cpp noStoredModeOldRoute |
| FR-006 | `networkModeStored` decides, src/gui/panels.cpp:895; MG-4379 answers yes for a lost mode | MG-4379's window test, after the merge |
| FR-007 | src/gui/panels.cpp:896 | listSaysNotChosenYet |
| FR-008 | docs/guides/privacy-security.md:188, docs/guides/ai-composer.md:24 | read; docs.guide_privacy_security |
| FR-009 | stand-in for Claude Code, 0 program starts | all of the above |
| US2/AC3 | src/gui/panels.cpp:895 | storedModeNoNotes, firstPickIsStoredAndShown after the restart |
| Edge: list closed without a pick | src/gui/panels.cpp:573 | listSaysNotChosenYet |
| Edge: a second program stores a mode | src/gui/panels.cpp:1072 | tests/gui/test_mg4318_settings_keep_newer.cpp |
