# Tasks: Clear key problems, error remedies and a setup summary before connecting (MG-1303)

Rewritten on 2026-12-31 with the plan. Boxes are ticked from a test log.

- [x] T001 (outside reader, closeout/reads-night-2.md section 26) [US1] Test slot `keyWithoutModelsKeepsTheWindow` in tests/gui/test_ai_connection_e2e.cpp
- [x] T002 (outside reader, closeout/reads-night-2.md section 26) [US1] "No models" counts as a problem of the key in src/gui/ai_connection.cpp (three places)
- [x] T003 (outside reader, closeout/reads-night-2.md section 26) [US2] Test slot `billingAndOverloadSayWhatToDo` in tests/gui/test_verb_reply_kept.cpp; every kind in tests/unit/test_resilience.cpp
- [x] T004 (outside reader, closeout/reads-night-2.md section 26) [US2] `messageWithRemedy` and the billing text in src/ai/provider/resilience.cpp; shown in the three windows
- [x] T005 (outside reader, closeout/reads-night-2.md section 26) [US3] Test slot `turnedOnAfterItsSummary` in tests/gui/test_cli_send_preview.cpp
- [x] T006 (outside reader, closeout/reads-night-2.md section 26) [US3] `setupSummary` and `turnOn` in src/qt/cli_studio_route.cpp; summary and button in src/gui/cli_route_settings_panel.cpp
- [x] T007 (outside reader, closeout/reads-night-2.md section 26) Register the three backlog tests in tests/online_offer.cmake; the sentence about turning it on in docs/guides/privacy-security.md
- [ ] T008 Build, run the quickstart regex, name the log here (closeout/group-1-logs/t9-area-406.log, 2026-12-31: green); the three planted faults of the spec (not run; they wait for the owner's yes)
- [ ] T009 The owner's yes to the new words (night-new-texts.md)
