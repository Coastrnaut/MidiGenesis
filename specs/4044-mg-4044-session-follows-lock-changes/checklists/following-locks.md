# Following Locks Checklist: Roles that still have to run in a session know the locks as they are

**Purpose**: Test the requirements for the moments of taking over, older proposals, the record, privacy and threads
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer finds the requirement well written, not that it is built.

## Requirement Completeness

- [x] CHK001 Are all moments at which locks are taken over listed? [Completeness, Spec §FR-001] Met: FR-001: before each role and before the review. A role after an approved plan is a role that starts (scenario 1.4).
- [x] CHK002 Are all kinds of lock named, and both directions, set and removed? [Completeness, Spec §FR-001, §SC-001] Met: FR-001 lists five kinds, "set ones and removed ones"; SC-001 counts both.
- [x] CHK003 Is it stated what becomes of proposals made before the lock changed? [Completeness, Spec §FR-005] Met: FR-005: refused with the lock named, or keeps its place.
- [x] CHK004 Is it stated what taking over must not change? [Completeness, Spec §FR-002, §FR-010] Met: FR-002: nothing else in the copy, not the open song. FR-010: no contact, no step.

## Requirement Clarity

- [x] CHK005 Is "out of date" defined by what differs between the songs? [Clarity, Spec §FR-006] Met: FR-006: more than its locks differs. The fourth clarification covers an edit that was taken back.
- [x] CHK006 Is it clear when the record gets an entry and when it does not? [Clarity, Spec §FR-004, §FR-008] Met: FR-004: at the start when something is locked, then at each change. FR-008: no entry without any lock.
- [x] CHK007 Is the text of the record fixed? [Clarity, Contract §Record] Met: The contract gives both texts.

## Requirement Consistency

- [x] CHK008 Is the difference between a refusal in the review and a refusal at the approval explained without contradiction to MG-3932? [Consistency, Spec §Clarifications] Met: First clarification: refused in the review. Third: a change that waits after the last role keeps waiting, as in MG-3932.
- [x] CHK009 Is the change to FR-009 of MG-3947 named? [Consistency, Spec §Clarifications] Met: Fourth clarification names FR-009 of MG-3947 and what replaces it.
- [x] CHK010 Do FR-003 and FR-008 agree on when a request differs from before? [Consistency] Met: FR-003 takes the text from the copy; FR-008 asks for the same bytes when the locks did not change, and then the copy did not either.

## Scenario and Edge Case Coverage

- [x] CHK011 Are roles that run at the same time covered? [Coverage, Spec §Edge Cases] Met: Edge case: all of them get the locks from the moment they start together.
- [x] CHK012 Are a lock during the last role and a lock that comes and goes during one role covered? [Coverage, Spec §US2] Met: Scenario 2.1 says "also when it was the last role"; scenario 2.3 is the lock that comes and goes.
- [x] CHK013 Are another branch, another song, an edit of the music and a cancelled session covered? [Edge Case, Spec §Edge Cases] Met: Edge cases name each of the four. "Another song" was missing and was added with the plan.
- [x] CHK014 Are saved sessions and interrupted runs covered or excluded? [Coverage, Spec §Edge Cases, §Out of Scope] Met: Edge cases: tied to the exact version as before; Out of Scope repeats it.
- [x] CHK015 Are locks that cannot be read covered? [Edge Case, Spec §Edge Cases] Met: Edge case: taken over as they are, every change refused, the record says so.

## Non-Functional Requirements

- [x] CHK016 Is the private reason of a region lock kept out of the request and of the record? [Privacy, Spec §FR-003, §FR-004] Met: FR-003 takes over the rule of MG-3947 FR-005; FR-004 says it for the record.
- [x] CHK017 Is it stated that no AI is contacted and no step of the budget is used? [Cost, Spec §FR-010] Met: FR-010.
- [x] CHK018 Is it stated how the run and the window share the song? [Reliability, Plan §Constraints, Research §D2] Met: Plan, constraints: two threads. Research D2: a guarded copy, and why no waiting.

## Acceptance Criteria Quality

- [x] CHK019 Can each success criterion be counted? [Measurability, Spec §SC-001 to §SC-004] Met: SC-001 to SC-003 are counts; SC-004 names the tests that must fail.
- [x] CHK020 Does each acceptance criterion of the ledger have a requirement and a planted fault? [Traceability, Quickstart] Met: AC-1: FR-001, FR-003, FR-004 and fault 1. AC-2: FR-005 and fault 2.
