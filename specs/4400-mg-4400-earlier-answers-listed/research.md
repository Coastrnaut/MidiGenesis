# Research: MG-4400

## R1. Where are the answers lost from sight?

- Finding: `create` has two early returns on a storing failure, before `stageResult` and before the result record. The task stays
  "running"; `buildApprovalInbox` lists only waiting tasks, and interrupted ones as recovered.
- Decision: go on to the hand-over. The action ends as "stored" with a failure, exactly as MG-4048 does when the AI fails.
- Alternative: let Approvals list answers of running tasks. Rejected: answers of an action still under way (also in another program) would
  be offered while more come.

## R2. The hand-over fails too

- Finding: with a locked file `stageResult` or the result record fails as well, and `create` returns that error.
- Decision: a separate error code, the data for a second try given to the caller, and the second try on the person's press.
- Alternative: a timer. Rejected: each try waits on the window's thread.
- Alternative: list each answer when it is stored. Rejected (spec, Clarifications): a stop of the program would then no longer show as
  "outcome unknown".

## R3. What the message needs

- Finding: a record holds the failure's code only ("ws.store.busy").
- Decision: two optional fields: the reason in words, and how many answers arrived without being stored.

## R4. A storing failure while keeping a refused answer

- Finding: `keepRefused` sets the same storing failure.
- Decision: the same path. With no stored answer but kept refused ones, the action ends as failed with its record, so the window can name
  where they are.
