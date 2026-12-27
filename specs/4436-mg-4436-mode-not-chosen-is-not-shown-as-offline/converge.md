# Outside converge: MG-4436

date 2026-12-24
commit fc642405e1
batch batch-01
outcome gaps (1)

Entry chain (studio window): `src/gui/mainwindow.cpp:556` creates the Models panel `ModelManager` -> list **Network mode** built `src/gui/panels.cpp:568-580`
(placeholder "Not chosen yet" :576, pick :578-580 -> setNetworkMode) -> `showMode` :903-908 (index -1 and accessible description while unchosen);
sentence above the list :599; note :892-900; reasons and status :983, :995, :1291; every send's address refusal `src/qt/netpolicy.cpp:131-134`;
local-model offer `src/gui/ai_connection.cpp:229-236`; Composer run's Offline source `src/gui/mainwindow.cpp:674-676`.
`modeStored_` comes from `qt::networkModeStored` (netpolicy.cpp:239), true for a lost mode (MG-4379).
Test: `test_unchosen_network_mode` (one program, all slots; registered by the loop at `tests/qt/CMakeLists.txt:667`), starts the real MainWindow with a stand-in for Claude Code.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|------|------|------|------|------|
| FR-001 | panels.cpp:576, :906 | test_unchosen_network_mode (listSaysNotChosenYet :156); tier_gate; Passed | "Not chosen yet"; checked | no |
| FR-002 | panels.cpp:576 placeholder (no entry); items :568-575 | test_unchosen_network_mode (listSaysNotChosenYet, tooltipsNameTheBatchThatGoesOn :303); Passed | tooltips checked | no |
| FR-003 | panels.cpp:578-580 -> setNetworkMode -> persistNetwork :909-915 | test_unchosen_network_mode (firstPickIsStoredAndShown :208, pickStoresOffline :234); Passed | n/a | no |
| FR-004 | panels.cpp:599, :983, :995, :1291; netpolicy.cpp:134; ai_connection.cpp:236; mainwindow.cpp:675 | test_unchosen_network_mode (messagesNameNoMode :179) checks the list sentence/labels, status, both gate reasons and the address refusal; test_studio; tier_gate; Passed. Not checked: the local-offer refusal (ai_connection.cpp:236) and the run that ends when hosts change before a choice (mainwindow.cpp:675; test_running_work_follows_offline checks the wording only after a chosen mode) | 4 of 6 table texts checked word for word | **yes** |
| FR-005 | no send condition changed (netpolicy, cli route) | test_unchosen_network_mode (notesWhileUnchosen, listSaysNotChosenYet: Claude Code still prepared); test_offline_stops_claude_code; tier_gate; Passed | n/a | no |
| FR-006 | netpolicy.cpp:239 (lost counts as stored) -> panels.cpp:892-900 lost note | backlog.mg_4379.lost_mode_counts_as_stored; tier_gate; Passed | lost-mode note checked there | no |
| FR-007 | panels.cpp:907 setAccessibleDescription | test_unchosen_network_mode (listSaysNotChosenYet "also as its description"); Passed | checked | no |
| FR-008 | n/a (doc only): docs/guides/privacy-security.md:276, docs/guides/ai-composer.md:24 | none reads these words (docs.guide_privacy_security; tier_fast,tier_gate; Passed checks other facts) | text present | no |
| FR-009 | stand-in Claude Code; `programStarts() == 0` | test_unchosen_network_mode; Passed | n/a | no |
| SC-001 | as FR-004 | messagesNameNoMode (labels of the panel do not claim Offline); Passed | checked | no |
| SC-002 | as FR-003 | firstPickIsStoredAndShown (3 rows, after restart); Passed | n/a | no |
| SC-003 | as FR-005 | as FR-005; Passed | n/a | no |
| SC-004 | as FR-009 | test_unchosen_network_mode; Passed | n/a | no |
| SC-005 | as FR-008 | none | text present | no |

## Gaps

1. FR-004: two rows of the spec's text table have no test: the local-model offer refusal before a choice (ai_connection.cpp:236) and the
   run ended by a host change before a choice (mainwindow.cpp:675). Appended as T013 (Phase 6: Convergence).

## Earlier converge (author's, kept)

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
