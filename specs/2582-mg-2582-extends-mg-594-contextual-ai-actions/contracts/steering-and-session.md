# Contract: steering and the selection-edits session (MG-2582)

- `applySteering(notes, replaced, steering, place)`: pure; changes start, duration and pitch of the fresh notes only inside `[begin, end)` and `[low, high]`. Order: density, register, contour. Drums: density only.
- `measureSteering(before, after, track, begin, end, steering)`: the measured values, what was reached, and the sentence of the preview.
- Codes: `ctx.steering` (steering with Revise), `orch.session.closed` (addTask on a session that is not active), `orch.dag.*` (invalid task).
- `SessionService::addTask(session, task, seed, actor)`: one transaction; the task is queued on the branch head; user or system only.
- `ContextActionService::create`: joins the newest active selection-edits session of the branch with fewer than 100 tasks, else starts one; records the plan approval for the grown plan.
- `contextActionSessions(store)`: ids of all sessions named by context.action records, older ones included.
- `ComposerServices::latestOpenSession`: the newest open session outside that set, else the newest open one.
