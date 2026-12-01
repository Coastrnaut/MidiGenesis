# Data model: MG-460 Task next action

Computed view only; nothing stored.

| Entity | Fields |
|---|---|
| NextActionView | kind (done, closed, decide_request, resume, approve_plan, define_milestones, start_run, review_candidate, decide_uncertain, retry_failed, approve_milestone, run_task, wait_running, blocked), personAction, task (plan key or milestone name), text, blocked[], done, unfinished, total, countsText |
| TaskWait | key, role, state, waitingFor [(plan key, state)], reason "waits for k1 (state), k2 (state)" |

Rules: done = succeeded + cancelled; unfinished = total - done. Waiting list = MG-358 `readyTasks(graph, states).blocked`
in topological order.
