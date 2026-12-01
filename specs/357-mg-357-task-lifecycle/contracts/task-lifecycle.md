# Contract: task lifecycle (MG-357)

The contract is the header `midigenesis/orchestration/task_lifecycle.h` in mg_core. It does not use Qt.

## Allowed transitions

| from | to | move | user | system | agent |
|---|---|---|---|---|---|
| queued | ready | prerequisites_met | | x | |
| queued | cancelled | cancel | x | x | |
| ready | running | start | | x | x |
| ready | queued | requeue | x | x | |
| ready | cancelled | cancel | x | x | |
| running | waiting_approval | submit_for_review | | x | x |
| running | succeeded | complete | | x | x |
| running | failed | fail | | x | x |
| running | interrupted | interrupt | | x | |
| running | uncertain | mark_uncertain | | x | |
| running | cancelled | cancel | x | x | |
| waiting_approval | succeeded | approve | x | | |
| waiting_approval | failed | reject | x | | |
| waiting_approval | queued | revise | x | | |
| waiting_approval | cancelled | cancel | x | x | |
| failed | queued | retry | x | | |
| failed | cancelled | cancel | x | x | |
| interrupted | queued | resume | x | | |
| interrupted | cancelled | cancel | x | x | |
| uncertain | queued | retry_uncertain | x | | |
| uncertain | failed | resolve_failed | x | | |
| uncertain | waiting_approval | reconcile | | x | |
| uncertain | cancelled | cancel | x | x | |

Any pair that is not in the table is refused with `orch.task.transition`. This includes moves from a state to itself and moves out of succeeded or cancelled. An actor that the table does not permit for the move is refused with `orch.task.actor`. A malformed actor label, or an agent role that is not a known role, is refused with `orch.task.actor_label`.

## Error codes

| Code | Meaning |
|---|---|
| `orch.task.transition` | The pair is not in the table. |
| `orch.task.actor` | The actor is not permitted for this move. |
| `orch.task.actor_label` | The actor label is malformed or names an unknown agent role. |
| `orch.task.reason` | The reason is invalid. |
| `orch.task.sequence` | The sequence number is 0. |
| `orch.task.task` | The record has no task id (null). |
| `orch.task.history` | The transition history is invalid. |

## Restart rule

`restartTarget(s, sent)` changes only a running task:

| `s` | `sent` | Result |
|---|---|---|
| running | false | interrupted |
| running | true | uncertain |
| any other state | either | nullopt |

The caller records the move with actor `system`.

## JSON

`taskTransitionTableToJson()` returns `{"schema":"mg.task.lifecycle/1","states":[...],"final":["succeeded","cancelled"],"transitions":[{"from","to","move","actors":[...]}]}`.

- `states` lists all 9 state names.
- `actors` is listed in the order user, system, agent.
