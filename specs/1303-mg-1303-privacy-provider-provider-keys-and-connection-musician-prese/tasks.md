# Tasks: Clear key problems, error remedies and a setup summary before connecting (MG-1303)

Rewritten on 2026-12-31 with the plan. Boxes are ticked from a test log.

- [ ] T001 [US1] Test slot `keyWithoutModelsKeepsTheWindow` in tests/gui/test_ai_connection_e2e.cpp
- [ ] T002 [US1] "No models" counts as a problem of the key in src/gui/ai_connection.cpp (three places)
- [ ] T003 [US2] Test slot `billingAndOverloadSayWhatToDo` in tests/gui/test_verb_reply_kept.cpp; every kind in tests/unit/test_resilience.cpp
- [ ] T004 [US2] `messageWithRemedy` and the billing text in src/ai/provider/resilience.cpp; shown in the three windows
- [ ] T005 [US3] Test slot `turnedOnAfterItsSummary` in tests/gui/test_cli_send_preview.cpp
- [ ] T006 [US3] `setupSummary` and `turnOn` in src/qt/cli_studio_route.cpp; summary and button in src/gui/cli_route_settings_panel.cpp
- [ ] T007 Register the three backlog tests in tests/online_offer.cmake; the sentence about turning it on in docs/guides/privacy-security.md
- [ ] T008 Build, run the quickstart regex, name the log here; the three planted faults of the spec
- [ ] T009 The owner's yes to the new words (night-new-texts.md)
