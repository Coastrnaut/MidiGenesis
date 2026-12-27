# Outside converge: MG-4439 (the usage is shown before a send)

- Date: 2026-12-24
- Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z)
- Batch: batch-04 (outside converge, decision 446 A3, 5b)
- Outcome: converged
- Gaps: 0

Entry point: studio window, AI verbs (Create page, tab AI verbs) with the Claude Code route -> src/gui/cli_verb_transport.cpp:75
`CliSendPreviewDialog` (W = src/gui/cli_send_preview.cpp) -> usage reader in src/qt/cli_studio_route.cpp (R).
Every test below is `tier_gate` and Passed in gate 2 (C:/GIT/MidiGenesis-tmp/spec6-logs/gate2/conv/gate2-results-02.tsv); test functions in
tests/gui/test_cli_send_preview.cpp unless named otherwise.

| Item | Caller from entry point | Gate test | User-facing text (checked?) | Gap |
|---|---|---|---|---|
| FR-001 | cli_verb_transport.cpp:75 -> W:220 showEvent reads -> W:236 Send off -> W:258-259 usageCame turns Send on | test_cli_send_preview (openedWindowShowsUsageBeforeSend); test_verb_reply_kept (personSeesUsageThenSends) | "reads your usage" line, both figures (checked) | none |
| FR-002, SC-002 | W:189 (no consent: nothing read, the window says when it is read) | test_cli_send_preview (nothingIsReadBeforeTheConsent, aConsentToAnotherTextAsksAgain) | W:189 text (checked) | none |
| FR-003, SC-001 | W:318 a press whose reading is due reads and shows, never sends on its own reading | test_cli_send_preview (anOldReadingIsShownAnewBeforeTheSend, sendReadsUsageAutomatically) | n/a | none |
| FR-004 | W:182 names code and reason, sends nothing | test_cli_send_preview (anUnreadableUsageIsNamedAndNothingIsSent) | code + reason (checked) | none |
| FR-005, SC-003 | W:147 finished -> W:273 endReading -> R:1346, R:1660 `cli.usage.read_stopped`, logged, not a failure | test_cli_send_preview (closingTheWindowEndsTheReading); test_claude_cli_usage_reader (aPersonStopsARunningReading, aPersonStopsTheWaitForATurn) | n/a | none |
| FR-006 | W:163, W:168 entered figures end the reading | test_cli_send_preview (enteredFiguresEndTheReading); test_proof_d_cases (weeklyStopRefusalAsTheOwnerClicks) | n/a | none |
| FR-007, SC-004 | src/ai/cli_send_guard.cpp unchanged | core.cli_send_guard (tier_gate, Passed) | n/a | none |
| FR-008 | W:202 "not reported" | test_cli_send_preview (aMissingFigureIsNotReported) | "not reported" (checked) | none |
| FR-009 | consent wording unchanged | test_claude_cli_studio_route (consentWordingIsTheApprovedText) | consent text (checked) | none |
| FR-010 | docs/guides/privacy-security.md:247-249 | docs.guide_privacy_security (tier_fast,tier_gate, Passed); read | by reading | none |
| FR-011 | stand-in for Claude Code in every test above | all of the above | n/a | none |

No test of its own (author's note, still true): two readings asked of one route at the same time, and a figure entered before the consent.
tasks.md boxes are all open (this reader ticks nothing); the planted-fault tasks T016-T024 have no red log named. No Convergence phase appended.
This replaces the author's own converge.md (commit 45f2e624d6).
