# Research: MG-460 Task next action

New source S822 (Microsoft, progress control guidelines), plus the reused sources S398 and S622 (NN/g status
visibility and progress indicators).

## R1 No percentage, no estimate

- Decision: one sentence for the next step, a waiting reason for each task, and the counts "N of M tasks done; K
  unfinished" as text.
- Rationale: S822 says a determinate (percentage) indicator is for operations with a known duration, and that text can
  show status for work that does not block the user. A song session has no known duration: tasks are unequal and some
  wait for the person. The AutoCreator forbids invented progress and ETA.
- Alternatives: a progress bar from done/total tasks (rejected: it would imply a predictable end); an indeterminate
  spinner (rejected: it says nothing about what to do).

## R2 Derived from the DAG

- Decision: readiness uses MG-358 `readyTasks` (all prerequisites succeeded); ready tasks are taken in topological order.
- Rationale: one authority for readiness; the test compares against the same function as an oracle over stored states.
- Alternatives: a separate heuristic (rejected: two answers to "what runs next").

## R3 Person's steps first

- Decision: the person's decisions that gate the run (open request decisions, resume, plan, milestones, start, reviews)
  come before the next automatic task.
- Rationale: S398. The person needs to know when the run waits for them; an AI step that cannot happen until then is
  not the "next" thing.
