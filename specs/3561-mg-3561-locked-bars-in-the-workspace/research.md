# Research: MG-3561

## R1 Put the rule into `lockViolations` or beside it?

**Decision**: beside it. **Why**: `lockViolations` is used for undo, redo, restore and for the check that a lock change changes only locks, and its keys stand in stored texts and tests. Inside it the rule would refuse going back (spec, User Story 2). **Other way looked at**: a switch on `lockViolations`; every caller would have to know it, and forgetting it would be silent.

## R2 Does asking in the service alone do?

**Decision**: no, both. The service is the last word, but several places store a branch or a proposal before they reach it, or tell a role that its result is fine. **Why**: FR-002.

## R3 Form of the stored list of locks

**Decision**: unchanged. It holds section names; two locked sections of one name stand there twice. **Why**: its fingerprint is stored with every version and compared by the role results. The place is worked out from the two versions instead.

## R4 What is in force when a change begins before the locked bars?

**Decision**: the rule of MG-3558: what holds at the first locked bar and at each change inside. A harmony lane edit stores a key change at a bar, the same data that this rule reads, so one function serves both.
