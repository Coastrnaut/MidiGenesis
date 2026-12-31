# Compose Send Checklist: Compose with an AI looks at the locks first

**Purpose**: Judge whether the requirements about when a request is stopped, what the person reads and what is kept are complete, clear and testable
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This list belongs to the reviewer. `[x]` means that the requirement is written well enough, not that the work is done.

## Requirement Completeness

- [x] CHK001 (outside reader: `closeout/converge-4883-4970-g12.md` "Boxes", met; text unchanged, confirmed in `closeout/box-verdicts-g14.md`, fourth batch) Are all moments at which the lock is asked named for both kinds of AI? [Completeness, Spec §FR-001, §FR-003]
- [x] CHK002 (outside reader: `closeout/converge-4883-4970-g12.md` "Boxes", met; text unchanged, confirmed in `closeout/box-verdicts-g14.md`, fourth batch) Is it defined what must not have happened when a request is refused at the press (question, job, booking, request)? [Completeness, Spec §US1]
- [x] CHK003 (outside reader: `closeout/converge-4883-4970-g12.md` "Boxes", met; text unchanged, confirmed in `closeout/box-verdicts-g14.md`, fourth batch) Is the fate of an answer that was paid for defined when the next request is stopped? [Completeness, Spec §FR-006]
- [x] CHK004 (outside reader: `closeout/converge-4883-4970-g12.md` "Boxes", met; text unchanged, confirmed in `closeout/box-verdicts-g14.md`, fourth batch) Is the way on after a refusal defined, including the way back to a finished song? [Completeness, Spec §FR-002, §SC-003]

## Requirement Clarity

- [x] CHK005 (outside reader: `closeout/converge-4883-4970-g12.md` "Boxes", met; text unchanged, confirmed in `closeout/box-verdicts-g14.md`, fourth batch) Is it clear when the text may say that nothing was sent and when it may not? [Clarity, Spec §FR-005]
- [x] CHK006 (outside reader: `closeout/converge-4883-4970-g12.md` "Boxes", met; text unchanged, confirmed in `closeout/box-verdicts-g14.md`, fourth batch) Is it clear which locks count, by naming one rule instead of describing a second one? [Clarity, Spec §FR-008]
- [x] CHK007 (outside reader: `closeout/converge-4883-4970-g12.md` "Boxes", met; text unchanged, confirmed in `closeout/box-verdicts-g14.md`, fourth batch) Is the order of the reasons at the press stated without doubt? [Clarity, Spec §Clarifications, §Edge Cases]

## Requirement Consistency

- [x] CHK008 (outside reader: `closeout/converge-4883-4970-g12.md` "Boxes", met; text unchanged, confirmed in `closeout/box-verdicts-g14.md`, fourth batch) Do the requirements about another open song agree with the rule that keeps a composed song for its own song? [Consistency, Spec §FR-007]
- [x] CHK009 (outside reader: `closeout/converge-4883-4970-g12.md` "Boxes", met; text unchanged, confirmed in `closeout/box-verdicts-g14.md`, fourth batch) Is "no offline song in its place" consistent with the rule that offline Compose stays unchanged? [Consistency, Spec §FR-004, §FR-009]

## Acceptance Criteria Quality

- [x] CHK010 (outside reader: `closeout/converge-4883-4970-g12.md` "Boxes", met; text unchanged, confirmed in `closeout/box-verdicts-g14.md`, fourth batch) Can each success criterion be counted (requests, questions, jobs, songs)? [Measurability, Spec §SC-001 to §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK011 (outside reader: `closeout/converge-4883-4970-g12.md` "Boxes", met; text unchanged, confirmed in `closeout/box-verdicts-g14.md`, fourth batch) Are a lock during the wait, one before the second request and one after the last request told apart? [Coverage, Spec §US2, §Edge Cases]
- [x] CHK012 (outside reader: `closeout/converge-4883-4970-g12.md` "Boxes", met; text unchanged, confirmed in `closeout/box-verdicts-g14.md`, fourth batch) Are unreadable locks and an edit that can't be stored covered? [Edge Case, Spec §Edge Cases]
- [x] CHK013 (outside reader: `closeout/converge-4883-4970-g12.md` "Boxes", met; text unchanged, confirmed in `closeout/box-verdicts-g14.md`, fourth batch) Is the closing of the window while a request is about to leave covered? [Edge Case, Spec §FR-010]

## Dependencies & Assumptions

- [x] CHK014 (outside reader: `closeout/converge-4883-4970-g12.md` "Boxes", met; text unchanged, confirmed in `closeout/box-verdicts-g14.md`, fourth batch) Are the limits of the feature named: compatible models elsewhere, failing saves, the parts of a composer session? [Assumption, Spec §Assumptions, §Clarifications]

## Notes

- The implement step reads these boxes and does not change them.
