# Contract: one transaction per decision (MG-4854)

## Core

- `AssignmentService::reassignIn(tx, ...)`, `SessionService::setModeIn(tx, ...)`, `CollaborativeMode::defineMilestonesIn(tx, ...)`: the same checks,
  errors and records as `reassign`, `setMode` and `defineMilestones`; they write into `tx` and never commit.
- `ResumeRouter::prepareSwitch(...)`: the checks of `switchProvider`, without a write; it returns the assignment to store and the version it expects.
- `commitDecision(tx, store, event, subject)`: commits. When the commit reports a failure, it reads `event` back and succeeds if it is stored.
- `applyHandoff`: every task and the approval, or nothing. An error of one task starts with the task's key.
- `RunPolicyService::apply`: mode, milestones and policy, or nothing.

## Words (unchanged; they now stay after the refresh)

| Where | Text |
|---|---|
| Handoff window | "Nothing was handed off: REASON" |
| Run policy panel | "Not applied: REASON" |
