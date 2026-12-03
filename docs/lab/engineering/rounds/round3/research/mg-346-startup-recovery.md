# MG-346 Startup recovery: research notes

Round 3 research note (one file per feature). New sources S648 and S649 are registered in docs/lab/engineering/research/sources.json
and docs/lab/engineering/research/source-register.md (read live on 2026-12-01, read-only page fetches). Claims are paraphrased. Nothing
was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S648 | Application Recovery and Restart (Win32) | Purpose | Lets an app save data and state before exiting after an unhandled exception or a hang, and optionally restart. | Crash-time saving is not guaranteed (kills, power loss), so recovery judges markers written during normal work. | A crash-time callback as the main signal. | `core.workspace_recovery_standalone` |
| S649 | Registering for Application Recovery (Win32) | Recovering after an exception or hang; update shutdowns | The callback must keep pinging or is terminated; save temporary copies periodically during normal work. | Periodic durable state plus a startup scan gives recovery without crash-time code. | Saving everything in the callback. | `core.workspace_recovery_standalone`, `test_studio_recovery` |

## Design summary

`mg::ws::scanRecovery` (Qt-free, read-only, no provider parameter) classifies the previous session from durable markers:
dirty when tasks were left running, when the latest checkpoint is not the MG-345 close checkpoint (MG-343 writes a stage
checkpoint when a session starts), or when the close does not name the current head; interrupted when the last close was
normal but tasks wait for Resume; clean otherwise (also for workspaces without any checkpoint, with a note). It reports
the stored head, the latest checkpoint and its drafts, active and interrupted tasks, the next task, pending proposals
and the MG-341 request decisions. `recoverSession` is the person's Recover: request-journal recovery (dispatched attempts
without a result become uncertain) and the MG-357 restart rule for running tasks; it never sends, resumes or deletes.
The studio scans before writing the new session-start marker; when needed it asks Recover (default) / Open read-only /
Export. Open read-only writes nothing; Export writes the stored version to a new project file (existing files refused)
and then opens read-only.

## Observed result (this host, 2026-12-01)

Core (memory store, simulated stop = objects abandoned without the close sequence): dirty with reasons, the scan wrote
nothing, the reported head, drafts, pending proposal and next task matched what existed before the stop; Recover moved
the running task with a dispatch intent to uncertain and the other to interrupted, listed the lost request for an
explicit decision, kept score, drafts and proposal and sent nothing; a normal close gave clean, a close that interrupted
a task gave interrupted, versions stored after the close gave dirty; a read-only opener could scan but not recover.
Studio (real files): see .autonomy/evidence/MG-346/.

## Limits

Simulated stop only (no process kill or power cut in this feature's tests; MG-339..MG-341 crash tests cover process
kills of the journal). An orchestration session that cannot be read is reported and left untouched. The full recovery
browser and restore-as-new-workspace are later features.
