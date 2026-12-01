# Integration: request journal (MG-340/341) x task lifecycle (MG-357/359)

Source base: source-revision.txt (merge of main 040057d8 with the MG-342..346 branch; the fix commit follows it).
Host: owner's Windows 11 development machine, MSVC. Light checks: Qt-free core-only build (Debug preset of the core
configuration) and the targeted core tests; the Release build and the Qt/studio journal tests run with MG-347 (see
.autonomy/evidence/MG-347/).

| Log | What |
|---|---|
| core-build.log | Qt-free core-only build (exit 0, /W4 /WX clean) |
| core-ctest.log | workspace, orchestration, session, journal, receipt, intent, in-flight, recovery, shutdown, routing and budget core tests: 31/31 passed, including the new core.workspace_journal_lifecycle_standalone |

What changed: for tasks of an orchestration session (session policy mg.session/1) the request journal no longer writes
tasks.status directly. Each outcome appends the MG-357 lifecycle move (permitted actor, next sequence) and the projection
in the journal's own transaction: receipt running -> waiting_approval (system) or uncertain -> waiting_approval
(system reconcile); failure / incomplete running -> failed (system); recover running -> uncertain (system mark_uncertain);
the person's retry uncertain/failed/interrupted -> queued and abandon -> cancelled (user). beginDispatch requires an
active session and a running task (a ready task is started by the system), records the MG-359 task.dispatch_intent and
otherwise refuses with ws.journal.task_state before anything is sent. Outcomes without a legal move leave the task alone
and carry "task_lifecycle":"no_legal_move" in the journal event. Tasks outside orchestration sessions keep the
MG-339..341 projection (no lifecycle history exists for them).

What the new test shows (memory store): intent -> dispatch -> receipt and a failed response leave the session loadable
with replayed state == tasks.status; dispatch is refused for a queued task and in a paused session (stand-in sender not
called); graceful shutdown (MG-345) with a request in flight is clean, marks the task uncertain, and the startup scan
(MG-346) reads every session (condition interrupted); a simulated crash followed by recoverSession marks the tasks
uncertain through mark_uncertain, the person's retry and abandon move them through retry_uncertain and cancel, and the
session loads after every step; a late receipt for a cancelled task stores the candidate and records no_legal_move.
