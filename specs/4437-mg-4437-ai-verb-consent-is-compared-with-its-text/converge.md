# Converge: MG-4437 (a consent counts only for the text the person saw)

Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/mg4436/ (compile checks). The tests have not run yet; the boxes in tasks.md stay open until a log exists.
Nothing is missing, nothing contradicts the spec.

| Item | Met by | Test |
|---|---|---|
| FR-001, FR-002, US1/AC1, AC2, SC-001 | src/ai/api_verb_route.cpp:176, :187 | window: tests/gui/test_api_verb_route.cpp aYesToAnotherTextAsksAgain; core: tests/ai/budget/api_verb_route_check.cpp consentTextCase |
| FR-003 | src/ai/api_verb_route.cpp:66 (amount 0, no song name) | consentTextCase: another amount |
| FR-004 | one text, src/ai/api_verb_route.cpp:109; shown by src/gui/api_verb_transport.cpp:40, checked again inside the send | both of the above |
| FR-005, US1/AC3 | src/gui/api_verb_transport.cpp (unchanged) | aYesToAnotherTextAsksAgain: 0 requests, the stored file unchanged |
| US1/AC4, SC-002 | src/ai/api_verb_route.cpp:176 | aYesToAnotherTextAsksAgain: a new route and window ask no more |
| FR-006, US2/AC1, SC-003 | tests/gui/test_consent_dialog.cpp | providerTextsKeepTheirNumbers, four rows |
| FR-007, US2/AC2 | include/midigenesis/workspace/consent_store.h:42, :59; src/qt/consent.cpp:78 | tests/core_standalone/mg2530_consent_rights_check.cpp ("no-number"); importedYesCountsForTheFirstText |
| FR-008, US2/AC3 | src/workspace/consent_store.cpp:48 | mg2530_consent_rights_check: number 1 is left out, as before |
| FR-009, SC-004 | the words moved unchanged | aYesToAnotherTextAsksAgain and providerTextsKeepTheirNumbers hold the full texts |
| FR-010 | docs/guides/privacy-security.md, "The tab AI verbs with the Claude API" | read; docs.guide_privacy_security |
| FR-011 | scripted provider, marked as mock | all of the above |
