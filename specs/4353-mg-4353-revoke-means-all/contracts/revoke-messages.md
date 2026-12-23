# Contract: what the window says after a withdrawal

The words are the program's, not a consent question. The lead approved them on 2026-12-23 as they stand here, also where they replace words of today.

| Case | Text |
|---|---|
| **Revoke all**, stored | All consents were taken back: AI providers, AI verbs, Claude Code and approved song batches. The next request asks again. |
| **Revoke consent**, stored | The consent for %1 (model '%2') was taken back, also for the AI verbs with this model. The next request asks again. |
| **Withdraw consent**, stored | Claude Code consent withdrawn for every project. The next send asks again. *(as today)* |
| nothing to take back | There was no consent to take back. |
| not stored | The consent was not taken back for good: %1. In this window nothing is sent without a new yes. After a restart, or in another MidiGenesis program, the old consent may still count. When the cause is gone, press the button again. |
| old entries stayed (added) | An old entry could not be removed from %1. This version no longer uses it; an older version of MidiGenesis might. |
| a request was stopped (added) | A running request was stopped. It may be charged, and it is not sent again. |
| a song batch is running here (added) | The song batch ends before its next song. |
| an open paid batch (added) | A batch is still with the provider. You can still ask for its answers; the window asks for your consent first. |

- `%1` of "not stored" is the system's reason with the file's name, never a full path, a key or an account name.
- Place: a line of its own below the consent buttons of the Provider studio, and the status line of the Claude Code panel. Both have an accessible
  name and are announced.
- **Revoke all** is always enabled. **Revoke consent** needs a chosen provider, as today.

## What a send does afterwards

| Way | Without a new yes | Preview or connection from before |
|---|---|---|
| Compose with AI, AI actions on a part | question | refused, nothing sent |
| AI verbs, Claude API | question of the provider, then of the song | "prepare the change again" |
| AI verbs, Claude Code | question of the song | question at Send |
| song batch, window and command line | `consent.stale`, reason "the approval was taken back"; the same plan can be approved again | stops before the next song |
| Get the batch results, Stop the batch | question, then the contact | - |
