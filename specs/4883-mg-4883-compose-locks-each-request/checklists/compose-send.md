# Compose Send Checklist: Compose with an AI looks at the locks first

**Purpose**: Judge whether the requirements about when a request is stopped, what the person reads and what is kept are complete, clear and testable
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This list belongs to the reviewer. `[x]` means that the requirement is written well enough, not that the work is done.

## Requirement Completeness

- [ ] CHK001 Are all moments at which the lock is asked named for both kinds of AI? [Completeness, Spec §FR-001, §FR-003]
- [ ] CHK002 Is it defined what must not have happened when a request is refused at the press (question, job, booking, request)? [Completeness, Spec §US1]
- [ ] CHK003 Is the fate of an answer that was paid for defined when the next request is stopped? [Completeness, Spec §FR-006]
- [ ] CHK004 Is the way on after a refusal defined, including the way back to a finished song? [Completeness, Spec §FR-002, §SC-003]

## Requirement Clarity

- [ ] CHK005 Is it clear when the text may say that nothing was sent and when it may not? [Clarity, Spec §FR-005]
- [ ] CHK006 Is it clear which locks count, by naming one rule instead of describing a second one? [Clarity, Spec §FR-008]
- [ ] CHK007 Is the order of the reasons at the press stated without doubt? [Clarity, Spec §Clarifications, §Edge Cases]

## Requirement Consistency

- [ ] CHK008 Do the requirements about another open song agree with the rule that keeps a composed song for its own song? [Consistency, Spec §FR-007]
- [ ] CHK009 Is "no offline song in its place" consistent with the rule that offline Compose stays unchanged? [Consistency, Spec §FR-004, §FR-009]

## Acceptance Criteria Quality

- [ ] CHK010 Can each success criterion be counted (requests, questions, jobs, songs)? [Measurability, Spec §SC-001 to §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are a lock during the wait, one before the second request and one after the last request told apart? [Coverage, Spec §US2, §Edge Cases]
- [ ] CHK012 Are unreadable locks and an edit that can't be stored covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 Is the closing of the window while a request is about to leave covered? [Edge Case, Spec §FR-010]

## Dependencies & Assumptions

- [ ] CHK014 Are the limits of the feature named: compatible models elsewhere, failing saves, the parts of a composer session? [Assumption, Spec §Assumptions, §Clarifications]

## Notes

- The implement step reads these boxes and does not change them.
