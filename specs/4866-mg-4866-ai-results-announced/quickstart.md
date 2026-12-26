# Quickstart

Build `mg_studio_tests` and `mg_core_tests` (the fake Claude Code program), then run offscreen:

```text
ctest --preset agent-ninja-release -R "ai_results_announced|accessible_alerts|verb_api_route_follows_limits|ai_change_announcement|candidate_decisions_panel|generator_browser|queue_controls_panel"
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
| US1.2 | an answer that came and couldn't be saved waits its turn after a stop | `aiPanel` (stopped, answer not saved) |
| US1.7 | a refused Apply of the AI panel isn't announced | `aiPanelCannotApply` |
| US1.7, US1.8 | a refused Apply, or the offline song, of the brief part isn't announced | `briefPartOffline` |
| US1.9 | "The pilot is done" although no song arrived | `batchPilotWithoutSongs` |
| US1.10 | Stop between two steps says nothing | `batchStopAfterThePilot` |
| US1.11, FR-004 | refused answers of an action count as stored | `partlyRefusedAction` |
| Edge case | nothing is announced while another program is in front | `anotherProgramInFront` |
| US2.1, US2.2 | a refusal isn't marked as one | `composerRefusal` |
| US2.1 | the session's own line is announced with the refusal | `composerRefusalBeforeOtherWords` |
| US2.1 | a second rejection isn't marked as a refusal | `restoredRefusal` |
| US2.3 | a refused AI change is announced twice | `refusedAndManual`, `restoredRefusal` |
| US3.1 | the cost limit isn't passed to the status bar | `limitIsNotedAndGoes` |
| US3.1 | the status bar changes the state of the connected AI | `limitIsNotedAndGoes` |
| US3.2 | the note stays after a new limit | `limitIsNotedAndGoes` |
| US3.3 | the note stays after a request that had room | `limitIsNotedAndGoes` |
| US3.2 | a late message of a dropped session marks the new one | `limitIsNotedAndGoes` |
| US4.1, US4.3 | Alt+R restores a candidate again | `altRNeverSpends`, `test_candidate_decisions_panel` |
| US4.2 | Alt+R releases the batch, or tries a task again | `altRNeverSpends` |
| US4.4 | Alt+R removes the previewed files | `altRNeverSpends` |
