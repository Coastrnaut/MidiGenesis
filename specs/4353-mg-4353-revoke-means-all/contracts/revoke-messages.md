# Contract: what the window says after a withdrawal

The words are the program's, not a consent question. They wait for the owner's yes (the lead, 2026-12-25).

## Until the owner's yes

| Case | Text (all sentences are older than this feature) |
|---|---|
| **Revoke all**, **Revoke consent**, stored | none, as before; the consent state above the buttons changes |
| **Withdraw consent**, stored | Claude Code consent withdrawn for every project. The next send asks again. |
| not stored | What is not saved: Revoke all (consent-withdrawals: the system's reason). *(or the name of the other button)* |
| old entries stayed (added) | Could not be deleted: consent-store.json. |
| a no to the question of the two batch buttons | Not sent: consent was declined for %1 (model '%2'). |

The line of a withdrawal that was not stored stays until one is stored.

## After the owner's yes

| Case | Text |
|---|---|
| **Revoke all**, stored | All consents were taken back: AI providers, AI verbs, Claude Code and approved song batches. The next request asks again. |
| **Revoke consent**, stored | The consent for %1 (model '%2') was taken back, also for the AI verbs with this model. The next request asks again. |
| **Revoke consent**, stored, for a local server | The consent for %1 (model '%2') was taken back. The next request asks again. |
| **Withdraw consent**, stored | Claude Code consent withdrawn for every project. The next send asks again. *(as today)* |
| nothing to take back | There was no consent to take back. |
| not stored, but the old entries were removed (new on 2026-12-25) | The withdrawal could not be recorded: %1. The consents were removed from the files of this studio, and in this window nothing is sent without a new yes. An approved song batch, or another MidiGenesis program that is open, may still use the old consent, also after a restart. When the cause is gone, press the button again. |
| neither | The consent could not be taken back for good: %1. In this window nothing is sent without a new yes. After a restart, or in another MidiGenesis program, the old consent may still count. When the cause is gone, press the button again. |
| old entries stayed (added) | An old entry could not be removed from %1. This version no longer uses it; an older version of MidiGenesis might. |
| a request was stopped (added) | A running request in this window was stopped. It may be charged, and it is not sent again. A request already on its way in another MidiGenesis program is not stopped; it is the last one that program sends without a new yes. |
| a no to the question of **Get the batch results** | Nothing was contacted: you did not allow it. The batch stays open. |
| a no to the question of **Stop the batch** | Nothing was contacted: you did not allow it. The batch stays open: Claude may still be working on it, and that costs. |
| a song batch is running here (added) | The song batch ends before its next song. |
| an open paid batch (added) | A batch is still with the provider. You can still ask for its answers; the window asks for your consent first. |

- Changed on 2026-12-28 as proposed in the owner's wording list for gate 12 (A7): "neither" and "a request was stopped". The stop reaches only the
  requests of this window's own connection. Another program looks at the withdrawal before its next request.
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
