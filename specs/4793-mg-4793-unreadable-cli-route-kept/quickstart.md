# Quickstart: check MG-4793

Build `mg_qt_tests` and `mg_studio_tests` (configure first: two new test files), then run offscreen with a time limit:

```text
ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(test_claude_cli_.*|test_mg4793_unreadable_cli_route|test_cli_send_preview|test_verb_reply_kept|test_factory_ask|test_factory_claude_check|test_proof_d_cases|test_ai_connection_wiring|test_offline_stops_claude_code|test_local_only_stops_claude_code|test_mg4379_lost_settings_window|test_local_offer_asks_first)$"
```

Expected: all pass. Everything lies in fresh temporary folders; only the stand-in for the claude program is started.

## Plants (each alone, then taken back)

| Plant | Change | Must be red |
|---|---|---|
| P1 | today's code: the read error is ignored | `refusedAndKept`, `aUsedUpCapStillHolds` |
| P2 | no check of single values | `refusedAndKept` (cap, count, proof run, withdrawn) |
| P3 | the file is not read again right before the start | `unreadableBetweenSendAndStart` |
| P4 | no notification at the start | `theWindowNamesTheFile` |
| P5 | ask only whether Claude Code is on | `theWindowNamesTheFile` |
| P6 | save after a repair without asking | `applyAfterARepairAsksAgain` |
| P7 | the file's count alone | `theCountNeverGoesDown` |
| P8 | no check for missing values | `refusedAndKept` (the rows "is missing") |
| P9 | a send uses what the window remembers | `aRepairedFileCountsInTheOpenWindow` |
| P10 | "off" of a newer version is trusted | `chosenOrUnknown` |
| P11 | the local offer asks only whether Claude Code is on | `unknownClaudeCodeAsked` |
| P12 | a consent without its answer counts | `aConsentWithoutItsAnswerDoesNotCount` |
| P13 | no check of the model shown | `anotherModelThanThePreview` |
