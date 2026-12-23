# Converge: MG-4439 (the usage is shown before a send)

Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/mg4436/compile-4439.log (compile check). The tests have not run yet; the boxes in tasks.md stay open until
a log exists. Nothing is missing, nothing contradicts the spec.

Tests without a file name are in tests/gui/test_cli_send_preview.cpp; W is src/gui/cli_send_preview.cpp, R is src/qt/cli_studio_route.cpp.

| Item | Met by | Test |
|---|---|---|
| FR-001, US1/AC1, AC2 | W:220, W:236, W:259 | openedWindowShowsUsageBeforeSend; tests/gui/test_verb_reply_kept.cpp personSeesUsageThenSends |
| FR-002, US1/AC3, AC4, SC-002 | W:189, W:220 | nothingIsReadBeforeTheConsent, personSeesUsageThenSends, aConsentToAnotherTextAsksAgain |
| FR-003, US1/AC5, SC-001 | W:318 | anOldReadingIsShownAnewBeforeTheSend, nothingIsReadBeforeTheConsent, sendReadsUsageAutomatically |
| FR-004, US2/AC1, AC2 | W:182, W:258 | anUnreadableUsageIsNamedAndNothingIsSent |
| US2/AC3 | W:168 | previewShowsExactBytesAndGuards, enteredFiguresEndTheReading |
| FR-005, US3/AC1, SC-003 | W:147, W:163, W:273; R:1487, R:1590, R:1703, R:1730 | closingTheWindowEndsTheReading; tests/qt/test_claude_cli_usage_reader.cpp aPersonStopsARunningReading, aPersonStopsTheWaitForATurn |
| FR-006, US3/AC2 | W:168 | enteredFiguresEndTheReading; tests/gui/test_proof_d_cases.cpp weeklyStopRefusalAsTheOwnerClicks |
| FR-007, SC-004 | src/ai/cli_send_guard.cpp is not changed | tests/core_standalone/cli_send_guard_check.cpp, not changed |
| FR-008 | W:202 | aMissingFigureIsNotReported |
| FR-009 | `consentWording` is not changed | tests/qt/test_claude_cli_studio_route.cpp consentWordingIsTheApprovedText |
| FR-010 | docs/guides/privacy-security.md:162 | read; docs.guide_privacy_security |
| FR-011 | stand-in for Claude Code | all of the above |
| Edge: Offline or Local only during a reading | R:1313, R:1589 (as before) | tests/qt/test_claude_cli_usage_reader.cpp offlineStopsRunningReading, offlineEndsTheWaitForATurn |

No test of its own: two readings asked of one route at the same time (R:1311), and a figure entered before the consent.
