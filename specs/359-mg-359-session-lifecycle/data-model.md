# Data model: MG-359 Session lifecycle

## Store records

These records live in the workspace store port and map one-to-one onto MG-319 tables.

- **SessionRecord** (`sessions`)
  - `id` (`ses_`), `branch` (`brn_`)
  - `mode`: guided | collaborative | autonomous
  - `briefHash`: optional, blob of kind brief
  - `policy`: JSON, 16 KiB at most
  - `status`: active | paused | completed | cancelled | interrupted
  - `createdAt`, `updatedAt`
- **TaskRecord** (`tasks`)
  - `id` (`tsk_`), `session`
  - `role`: 1 to 32 bytes
  - `scope`: JSON, 4000 bytes at most
  - `baseRevision` (`rev_`)
  - `readSet`, `writeSet`: JSON, 16 KiB at most
  - `providerProfile`: 1 to 64 bytes
  - `seed`, `callBudget` (0 or more)
  - `status`: the MG-319 vocabulary
  - `reason`: 2000 bytes at most
  - `createdAt`, `updatedAt`
- **TaskDependencyRecord** (`task_dependencies`): `task`, `dependsOn`.
- **EventRecord** (existing): kinds `task.transition`, `task.dispatch_intent`, `session.created`, `session.stage`, `session.mode`, `session.status`.

## Service view

- **SessionConfig**
  - `mode`
  - `branch`: branch name or `brn_` id
  - `brief`: 16 KiB at most
  - `checkpointSeconds`: 1 to 3600, default 10
  - `maxRevisionRounds`: 0 to 10, default 2
  - `seed`
  - `stage`: default plan
- **SessionStage**: plan | foundation | sections | arrangement | review | approval | done. These are ordered.
- **SessionView**: the record, config values, stage, brief text, tasks in queue order, and the rebuilt `TaskGraph`.
- **SessionTaskView**
  - `id`, `key`, `kind`, `region`, `role`, `queue`
  - `state`: replayed from the event history
  - `prerequisites`: plan keys
  - `dispatchIntent`
  - `history`: the transition records
  - `record`: the stored `TaskRecord`
- **RecoveryReport**: `moved` (task id with its new state), `sessionInterrupted`.

## Rules

- **Session status**
  - active ↔ paused: user only.
  - Any non-final status → cancelled: user or system. All non-final tasks are cancelled in the same transaction.
  - active or paused → completed: user or system, only when every task is final.
  - active or paused → interrupted: recovery only, and only if it moved a task.
  - interrupted → active: user only.
- **Task transitions**: refused when the session is cancelled or completed, except a cancel in progress. Refused while the session is paused or interrupted, except moves by the user and system cancels.
- **Stage**: the system may advance exactly one step forward. The user may set any stage.
- **Mode**: changed by the user only. Main as the branch target requires guided mode.
