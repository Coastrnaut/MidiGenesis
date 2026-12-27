# Quickstart

Build `mg_studio_tests` and `mg_core_tests` (the fake Claude Code program), then run offscreen:

```text
ctest --preset agent-ninja-release -R "cli_send_preview|verb_reply_kept|verb_api_route_follows_limits"
```

Expected: all pass, 0 requests at a real provider.

| Acceptance point | Planted fault | Must turn red |
|---|---|---|
| US1.1 | the sentence about the call is left out | `stopKeepsTheCall`, `stoppedWholeAnswerThatWasNotSaved` |
| US1.1 | in the brief part the reason comes before the call | `stoppedWholeAnswerThatWasNotSaved` |
| US1.2 | the saved stream isn't named | `stoppedAnswerFileIsNamed` |
| US1.3 | the outcome record leaves out the call number | `stopKeepsTheCall` |
| US2.1 | an unsent window says nothing | `closedBeforeSendSaysSo` |
| US2.2 | "so nothing was sent" is said beside a paid Write | `paidWriteWithAnUnsentRepair` |
| US3.1 | a cancelled API request says nothing | `cancelledApiRequestSaysItWent` |
