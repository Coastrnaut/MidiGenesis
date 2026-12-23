# Converge: MG-4400 (a later answer that can't be stored doesn't hide the earlier ones)

Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/kept-answers/.

| Item | Code | Test | Result |
|---|---|---|---|
| FR-001 listed when the action ends | src/orchestration/contextual_actions.cpp:821, src/gui/context_ai_actions.cpp:295 | tests/gui/test_mg4400_earlier_answers_listed.cpp:274 laterStoreFails; tests/core_standalone/mg4400_earlier_answers_check.cpp:44 laterStoreFails | not run yet |
| FR-002 the message | src/gui/context_action_dialog.cpp:216, src/orchestration/contextual_actions.cpp:521 | tests/gui/test_mg4400_earlier_answers_listed.cpp:274 laterStoreFails | not run yet |
| FR-003 the record | src/orchestration/contextual_actions.cpp:903 | tests/gui/test_mg4400_earlier_answers_listed.cpp:274 laterStoreFails; tests/core_standalone/mg4400_earlier_answers_check.cpp:44 laterStoreFails; tests/core_standalone/mg4400_earlier_answers_check.cpp:79 recordOnly | not run yet |
| FR-004 not listed yet, then "Open approvals" | src/orchestration/contextual_actions.cpp:916, src/gui/context_action_dialog.cpp:259, src/gui/context_action_dialog.cpp:232 | tests/gui/test_mg4400_earlier_answers_listed.cpp:317 handOverFails; tests/gui/test_mg4400_earlier_answers_listed.cpp:356 endNotRecorded; tests/core_standalone/mg4400_earlier_answers_check.cpp:60 handOverAgain; tests/core_standalone/mg4400_earlier_answers_check.cpp:79 recordOnly | not run yet |
| FR-005 nothing is sent | finish() has no connection to a model | tests/gui/test_mg4400_earlier_answers_listed.cpp:274 laterStoreFails; tests/gui/test_mg4400_earlier_answers_listed.cpp:317 handOverFails (3 requests, never more) | not run yet |
| FR-006 nothing kept: the reason, as today | src/orchestration/contextual_actions.cpp:823 | tests/core_standalone/mg4400_earlier_answers_check.cpp:95 firstStoreFails | not run yet |
| FR-007 only refused answers | src/orchestration/contextual_actions.cpp:872 | tests/core_standalone/mg4400_earlier_answers_check.cpp:105 refusedThenStoreFails | not run yet |
| FR-008 the song doesn't change | - | tests/gui/test_mg4400_earlier_answers_listed.cpp:274 laterStoreFails; tests/core_standalone/mg4400_earlier_answers_check.cpp:44 laterStoreFails | not run yet |
| FR-009 the guide | docs/guides/ai-composer.md:186 | by reading | not run yet |
| SC-001 2 of 2 listed | as FR-001 | tests/gui/test_mg4400_earlier_answers_listed.cpp:274 laterStoreFails | not run yet |
| SC-002 both numbers and the reason | as FR-002, FR-004 | tests/gui/test_mg4400_earlier_answers_listed.cpp:274 laterStoreFails; tests/gui/test_mg4400_earlier_answers_listed.cpp:317 handOverFails | not run yet |
| SC-003 1 press lists 2 of 2 | as FR-004 | tests/gui/test_mg4400_earlier_answers_listed.cpp:317 handOverFails | not run yet |
| SC-004 every plant fails its case | C:/GIT/MidiGenesis-tmp/spec-handover/planted-4400-*.patch | quickstart.md | not run yet |

Open: the answer that couldn't be stored isn't kept for another try (spec, Assumptions).
