# Research: one transaction for a handoff and for a policy change (MG-4854)

## Undo everything, or name the tasks that moved

- **Decision**: one transaction for all moves and the approval.
- **Rationale**: the store has one write transaction that is dropped whole when a step fails. The person decides once for all tasks, so a part of it
  is not what they decided.
- **Alternatives considered**: naming the moved tasks in the message. The approval record could still fail, and then tasks would sit with a provider
  without a recorded approval.

## How the services share a transaction

- **Decision**: variants that take the caller's transaction: `reassignIn`, `setModeIn`, `defineMilestonesIn`.
- **Rationale**: `transitionIn` does the same for the approval of a version. A view read through the transaction sees the steps before it, so
  the milestones are checked against the new mode.
- **Alternatives considered**: a store that hides one transaction behind another; it would touch every caller of the store.

## The checks that read the journal and the tool loops

- **Decision**: they run before the transaction opens (`prepareSwitch`), as today.
- **Rationale**: they read through the store, which allows one open transaction. The version of every assignment is checked again inside the
  transaction, so a task that changed in between is refused.

## A commit that fails although it was stored

- **Decision**: read the last event of the decision back. If it is there, the decision counts as stored.
- **Rationale**: the store can report a failure after the data is on disk. "Nothing was handed off" would then be false.
