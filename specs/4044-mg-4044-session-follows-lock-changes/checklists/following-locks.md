# Following Locks Checklist: Roles that still have to run in a session know the locks as they are

**Purpose**: Test the requirements for the moments of taking over, older proposals, the record, privacy and threads
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer finds the requirement well written, not that it is built.

## Requirement Completeness

- [ ] CHK001 Are all moments at which locks are taken over listed? [Completeness, Spec §FR-001]
- [ ] CHK002 Are all kinds of lock named, and both directions, set and removed? [Completeness, Spec §FR-001, §SC-001]
- [ ] CHK003 Is it stated what becomes of proposals made before the lock changed? [Completeness, Spec §FR-005]
- [ ] CHK004 Is it stated what taking over must not change? [Completeness, Spec §FR-002, §FR-010]

## Requirement Clarity

- [ ] CHK005 Is "out of date" defined by what differs between the songs? [Clarity, Spec §FR-006]
- [ ] CHK006 Is it clear when the record gets an entry and when it does not? [Clarity, Spec §FR-004, §FR-008]
- [ ] CHK007 Is the text of the record fixed? [Clarity, Contract §Record]

## Requirement Consistency

- [ ] CHK008 Is the difference between a refusal in the review and a refusal at the approval explained without contradiction to MG-3932? [Consistency, Spec §Clarifications]
- [ ] CHK009 Is the change to FR-009 of MG-3947 named? [Consistency, Spec §Clarifications]
- [ ] CHK010 Do FR-003 and FR-008 agree on when a request differs from before? [Consistency]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are roles that run at the same time covered? [Coverage, Spec §Edge Cases]
- [ ] CHK012 Are a lock during the last role and a lock that comes and goes during one role covered? [Coverage, Spec §US2]
- [ ] CHK013 Are another branch, another song, an edit of the music and a cancelled session covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Are saved sessions and interrupted runs covered or excluded? [Coverage, Spec §Edge Cases, §Out of Scope]
- [ ] CHK015 Are locks that cannot be read covered? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK016 Is the private reason of a region lock kept out of the request and of the record? [Privacy, Spec §FR-003, §FR-004]
- [ ] CHK017 Is it stated that no AI is contacted and no step of the budget is used? [Cost, Spec §FR-010]
- [ ] CHK018 Is it stated how the run and the window share the song? [Reliability, Plan §Constraints, Research §D2]

## Acceptance Criteria Quality

- [ ] CHK019 Can each success criterion be counted? [Measurability, Spec §SC-001 to §SC-004]
- [ ] CHK020 Does each acceptance criterion of the ledger have a requirement and a planted fault? [Traceability, Quickstart]
