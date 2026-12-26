# Quickstart

Build `mg_studio_tests` and `mg_core_tests` (the fake Claude Code program), then run offscreen:

```text
ctest --preset agent-ninja-release -R "cli_send_preview|verb_reply_kept|verb_api_route_follows_limits|safe_questions|proof_e"
```

Expected: all pass, 0 requests at a real provider.

| Acceptance point | Planted fault | Must turn red |
|---|---|---|
| US1.1, US1.2 | "Stop the request and close" is preset | `aRunningSendKeepsTheWindow`, `listMatchesSource` |
| US1.3 | the window doesn't close after the stop | `stopAndCloseKeepsTheCall` |
| US1.4 | the question stays when the send ends | `questionGoesWhenTheSendEnds` |
| US2.1 | the sentence about the call is left out | `stopAndCloseKeepsTheCall`, `stoppedWholeAnswerThatWasNotSaved` |
| FR-006 | the outcome record leaves out the call number | `stopAndCloseKeepsTheCall` |
| US2.2 | the saved stream isn't named | `stoppedAnswerFileIsNamed` |
| US2.3 | an unsent window says nothing | `closedBeforeSendSaysSo` |
| US2.4 | a cancelled API request says nothing | `cancelledApiRequestSaysItWent` |
