# Outside converge: MG-4400

date 2026-12-24
commit fc642405e1
batch batch-01
outcome gaps (1)

Entry chain (studio window action): context menu / toolbar **AI Regenerate / Vary / Revise** `src/gui/context_ai_actions.cpp:76` -> `openAction` :205 `new ContextActionDialog`
-> Create button `src/gui/context_action_dialog.cpp:174` -> `createCandidates` :428 -> `storeCandidates` :463 -> `ContextActionService::create`
`src/orchestration/contextual_actions.cpp:648` (store failure :833, record :916) -> back in the window :474-484 (`showUnfinished` :358-368) ->
Open approvals :385 `listUnfinished` :370 -> `ContextActionService::finish` contextual_actions.cpp:930; Approvals refresh `context_ai_actions.cpp:293-298`.
The window test starts the real MainWindow, connects the model and calls `ContextAiActions::openAction` (tests/gui/test_mg4400_earlier_answers_listed.cpp:239-250).
Registration: `tests/qt/CMakeLists.txt:2127-2134`, `tests/ai_actions.cmake:46-50`.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|------|------|------|------|------|
| FR-001 | chain above; contextual_actions.cpp:833 keeps going to the hand-over; context_ai_actions.cpp:293 | backlog.mg4400.ac01_later_store_fails; tier_gate; Passed; backlog.mg4400.ac01_answers_listed_core; tier_gate; Passed | Approvals count 2 checked (:277) | no |
| FR-002 | context_action_dialog.cpp:258-271 storedStatusText; :358-368 showUnfinished; contextual_actions.cpp:527 | ac01_later_store_fails, ac02_hand_over_fails; Passed | "2 of 3 alternatives stored; they wait in Approvals. The rest stopped: ..."; "1 more answer arrived but could not be stored: "; checked (:275-276, :311-312) | no |
| FR-003 | contextual_actions.cpp:722-723, :916, :1055 | ac01_later_store_fails (record.requests 3, candidates 2, unstored 1 :286-288); ac01_answers_listed_core (recordOnly); Passed | n/a | no |
| FR-004 | context_action_dialog.cpp:358-368, :370-389; contextual_actions.cpp:930 | ac02_hand_over_fails, ac03_end_not_recorded; ac01_answers_listed_core (handOverAgain, recordOnly); Passed | "... are not listed in Approvals yet ... Press Open approvals ..."; "... listed in Approvals, but the end of the action isn't recorded yet"; checked (:311, :349) | no |
| FR-005 | finish() (contextual_actions.cpp:930) sends nothing; window :429 asks nothing while unfinished | ac01/ac02/ac03 (`model_->calls == 3` throughout); Passed | "Nothing was sent again." shown (:367); checked via "nothing was sent again" (:275) | no |
| FR-006 | contextual_actions.cpp:833 (keptNothing -> error); window :481-484 "Not created: %1" | ac01_answers_listed_core (firstStoreFails); Passed | "Not created: <reason>" not checked in the window | no |
| FR-007 | contextual_actions.cpp:860-873 (only refused kept -> failed); window :490-491 stateText | ac01_answers_listed_core (refusedThenStoreFails: Failed, "AI activity", "could not be stored"); Passed. Second clause (the failed end cannot be written either -> the window gives the reason): no test | stateText checked in core only | **yes** |
| FR-008 | no write to the song branch on this path | ac01_later_store_fails (head unchanged :278); core laterStoreFails; Passed | "The song has not changed." | no |
| FR-009 | n/a (doc only): docs/guides/ai-composer.md:196-201 | none (no docs test reads it) | text present | no |
| SC-001 | as FR-001/FR-005 | ac01_later_store_fails; Passed | n/a | no |
| SC-002 | as FR-002/FR-004 | ac01, ac02 (`!contains("Not created")`); Passed | checked | no |
| SC-003 | as FR-004 | ac02_hand_over_fails (:327-335); Passed | n/a | no |
| SC-004 | n/a (process): planted-4400-*.patch (10) in C:/GIT/MidiGenesis-tmp/spec-handover/, logs plant-4400-*.log and plants-table*.txt in C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/ (present) | none (not a gate test) | n/a | no |
| SC-005 | as FR-009 | none | text present | no |

## Gaps

1. FR-007, second clause: an action that kept only refused answers and then cannot write its failed end has no test showing the window's reason. Appended as T016 (Phase 6: Convergence).

## Earlier converge (author's, kept)

# Converge: MG-4400 (a later answer that can't be stored doesn't hide the earlier ones)

Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/.

| Item | Code | Test | Result |
|---|---|---|---|
| FR-001 listed when the action ends | src/orchestration/contextual_actions.cpp:821, src/gui/context_ai_actions.cpp:297 | tests/gui/test_mg4400_earlier_answers_listed.cpp:254 laterStoreFails; tests/core_standalone/mg4400_earlier_answers_check.cpp:44 laterStoreFails | pass (own-3.log, plants-table.txt, plants-table-2.txt) |
| FR-002 the message | src/gui/context_action_dialog.cpp:216, src/orchestration/contextual_actions.cpp:521 | tests/gui/test_mg4400_earlier_answers_listed.cpp:254 laterStoreFails | pass (own-3.log, plants-table.txt, plants-table-2.txt) |
| FR-003 the record | src/orchestration/contextual_actions.cpp:903 | tests/gui/test_mg4400_earlier_answers_listed.cpp:254 laterStoreFails; tests/core_standalone/mg4400_earlier_answers_check.cpp:44 laterStoreFails; tests/core_standalone/mg4400_earlier_answers_check.cpp:98 recordOnly | pass (own-3.log, plants-table.txt, plants-table-2.txt) |
| FR-004 not listed yet, then "Open approvals" | src/orchestration/contextual_actions.cpp:916, src/gui/context_action_dialog.cpp:259, src/gui/context_action_dialog.cpp:232 | tests/gui/test_mg4400_earlier_answers_listed.cpp:297 handOverFails; tests/gui/test_mg4400_earlier_answers_listed.cpp:336 endNotRecorded; tests/core_standalone/mg4400_earlier_answers_check.cpp:60 handOverAgain; tests/core_standalone/mg4400_earlier_answers_check.cpp:98 recordOnly | pass (own-3.log, plants-table.txt, plants-table-2.txt) |
| FR-005 nothing is sent | finish() has no connection to a model | tests/gui/test_mg4400_earlier_answers_listed.cpp:254 laterStoreFails; tests/gui/test_mg4400_earlier_answers_listed.cpp:297 handOverFails (3 requests, never more) | pass (own-3.log, plants-table.txt, plants-table-2.txt) |
| FR-006 nothing kept: the reason, as today | src/orchestration/contextual_actions.cpp:823 | tests/core_standalone/mg4400_earlier_answers_check.cpp:106 firstStoreFails | pass (own-3.log, plants-table.txt, plants-table-2.txt) |
| FR-007 only refused answers | src/orchestration/contextual_actions.cpp:872 | tests/core_standalone/mg4400_earlier_answers_check.cpp:116 refusedThenStoreFails | pass (own-3.log, plants-table.txt, plants-table-2.txt) |
| FR-008 the song doesn't change | - | tests/gui/test_mg4400_earlier_answers_listed.cpp:254 laterStoreFails; tests/core_standalone/mg4400_earlier_answers_check.cpp:44 laterStoreFails | pass (own-3.log, plants-table.txt, plants-table-2.txt) |
| FR-009 the guide | docs/guides/ai-composer.md:186 | by reading | read; the docs tests have not run on this branch |
| SC-001 2 of 2 listed | as FR-001 | tests/gui/test_mg4400_earlier_answers_listed.cpp:254 laterStoreFails | pass (own-3.log, plants-table.txt, plants-table-2.txt) |
| SC-002 both numbers and the reason | as FR-002, FR-004 | tests/gui/test_mg4400_earlier_answers_listed.cpp:254 laterStoreFails; tests/gui/test_mg4400_earlier_answers_listed.cpp:297 handOverFails | pass (own-3.log, plants-table.txt, plants-table-2.txt) |
| SC-003 1 press lists 2 of 2 | as FR-004 | tests/gui/test_mg4400_earlier_answers_listed.cpp:297 handOverFails | pass (own-3.log, plants-table.txt, plants-table-2.txt) |
| SC-004 every plant fails its case | C:/GIT/MidiGenesis-tmp/spec-handover/planted-4400-*.patch | quickstart.md | pass (own-3.log, plants-table.txt, plants-table-2.txt) |

Open: the answer that couldn't be stored isn't kept for another try (spec, Assumptions).
