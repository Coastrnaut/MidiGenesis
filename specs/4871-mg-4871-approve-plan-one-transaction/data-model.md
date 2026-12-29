# Data model: MG-4871

One new event, `plan.llm.run`: this plan's generation has begun. It holds the event schema and the plan attempt, is written once for each
attempt by `noteRunStarted`, and a second call writes nothing. Otherwise no new records. One approval stores together, in one commit:

| Record | Written by | Notes |
|---|---|---|
| plan revision (plan.revision event + draft blob) | saveIn | edited draft as reviewed |
| session row, brief blob, tasks, dependencies, session.created | createIn | tasks queued |
| plan "start" decision (names the session) | recordStartIn | plan becomes Started |
| llm_plan.adopted event (attempt, plan, session, hashes, divergences, decisions) | adoptAndStart | one new field `runs_noted: true` (ruling 502): every run of this plan is noted; absent in approvals of earlier versions. MG-3985 adds `run` (roles, lead_genre, lead_seconds) |
| plan approval mode decision | decidePlanIn | guided sessions only |
| Queued→Ready transitions of tasks without prerequisites | transitionIn | system actor |

States of a proposal: Proposed/OfflineFallback → Adopted (all of the above) → Adopted with a run (a task started, an
attempt stored, a tool turn recorded on one of its tasks, a composer resume record naming the session in any state, or the event `plan.llm.run`). "Adopted, no run" is the state that `resumeApproved` serves.

The composer resume record (`composer.resume`, schema unchanged) has one new optional field, `never_ran: true`: the start was refused after the
record was made. Older programs ignore it. The composer writes this record only for a run with a model; a run without one leaves none.
