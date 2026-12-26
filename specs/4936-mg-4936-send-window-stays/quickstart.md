# Quickstart

Build `mg_studio_tests` and `mg_core_tests` (the fake Claude Code program), then run offscreen:

```text
ctest --preset agent-ninja-release -R "cli_send_preview|safe_questions|claude_cli_studio_route|claude_cli_invoker|verb_reply_kept"
```

Expected: all pass, 0 requests at a real provider.

| Acceptance point | Planted fault | Must turn red |
|---|---|---|
| US1.1, US1.2 | Escape and the close button end the window during a send | `aRunningSendKeepsTheWindow`, `slowSendKeepsItsReply` |
| US1.3 | Stop isn't passed on | `stopKeepsTheCall` |
| US1.4 | today's single Stop, forgotten when there is no request yet | `earlyStopStartsNothing` |
| US1.7 | the look right before the text is handed over is gone | `test_claude_cli_invoker` `cancelDuringTheStartWritesNothing` |
| US1.8 | the look at Stop after a refusal of the provider is gone | `test_claude_cli_studio_route` `stopDuringAProviderRefusalIsAStop` |
| US1.5 | the Stop isn't cleared for the next send | `earlyStopStartsNothing` |
| US2.1, US2.2 | the thread uses the window again, and the window doesn't wait for it | `destroyedWindowKeepsTheCall` |
| US2.1 | the outcome of a destroyed window is dropped | `destroyedWindowKeepsTheCall` |
| US3.1, US3.2, US3.3 | the studio closes without the question | `closeStudioDuringASend` |
| US3.4 | the active window becomes the parent; a part of the panel doesn't name its window | `askingWindowOwnsTheSendWindow`; `thePanelNamesItsWindow` |
| Edge case: an answer during the question | the studio closes although an answer arrived | `answerDuringTheClosingQuestion` |
