# Quickstart

Build `mg_studio_tests` and `mg_core_tests` (the fake Claude Code program), then run offscreen:

```text
ctest --preset agent-ninja-release -R "ai_results_announced|accessible_alerts|verb_api_route_follows_limits|candidate_decisions_panel|generator_browser|queue_controls_panel"
```

Expected: all pass, 0 requests at a real provider. What each window announces is in [contracts/announcements.md](contracts/announcements.md).

| Acceptance point | Planted fault | Must turn red |
|---|---|---|
| US1.1, US1.2 | the AI panel announces nothing | `aiPanel` |
| US1.1, US1.2 | the brief part announces nothing | `briefPart` |
| US1.2, FR-002 | a request that the person stopped interrupts | `briefPart` |
| FR-003 | a Send that does nothing is not announced | `aiPanelSendDidNothing` |
| US1.3 | the end of a step in the batch window isn't announced | `batchWindow` |
| US1.3 | a fault in the batch window isn't announced | `batchWindowThatCannotStart` |
| Edge case | a hidden window announces its own result | `batchWindowOutOfSight` |
| US1.4 | the send window announces nothing | `sendWindowRefuses`, `sendWindowKeepsEscape` |
| US1.5 | the action window announces nothing | `failedAction` |
| US1.5, FR-004 | the studio says that candidates wait although none was stored | `failedAction` |
| US1.6 | the announcement moves the focus | `aiPanel` |
| US2.1, US2.2 | a refusal isn't marked as one | `composerRefusal` |
| US3.1 | the cost limit isn't passed to the status bar | `test_verb_api_route_follows_limits` |
| US4.1, US4.3 | Alt+R restores a candidate again | `altRNeverSpends`, `test_candidate_decisions_panel` |
| US4.2 | Alt+R releases the batch, or tries a task again | `altRNeverSpends` |
