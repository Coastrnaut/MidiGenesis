# Data model: MG-4871

No new records. One approval stores together, in one commit:

| Record | Written by | Notes |
|---|---|---|
| plan revision (plan.revision event + draft blob) | saveIn | edited draft as reviewed |
| session row, brief blob, tasks, dependencies, session.created | createIn | tasks queued |
| plan "start" decision (names the session) | recordStartIn | plan becomes Started |
| llm_plan.adopted event (attempt, plan, session, hashes, divergences, decisions) | adoptAndStart | unchanged format |
| plan approval mode decision | decidePlanIn | guided sessions only |
| Queued→Ready transitions of tasks without prerequisites | transitionIn | system actor |

States of a proposal: Proposed/OfflineFallback → Adopted (all of the above) → Adopted with a run (a task started, an
attempt stored, a tool turn recorded on one of its tasks, or a composer resume record naming the session). "Adopted, no run" is the state that `resumeApproved` serves.
