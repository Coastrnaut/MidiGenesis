# Value Rule Checklist: A tempo, metre or key typed in the Plan editor is used

**Purpose**: Check the quality of the requirements for the value rule, the boxes, the line and the record
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Ownership**: Reviewer-owned. `[x]` means that the reviewer finds the requirement well written, not that it is built.

## Requirement Completeness

- [ ] CHK001 Is the used value defined for every pair of reviewed value (brief's, plan's, neither) and box (on, off)? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 Is the outcome defined for an emptied key field while the keys differ? [Completeness, Spec §Clarifications, Edge Cases]
- [ ] CHK003 Are the texts of the line and of the status given word for word for each source? [Completeness, Spec §FR-007, §FR-008]

## Requirement Clarity

- [ ] CHK004 Is "equal" defined for keys, with examples of equal and of different keys? [Clarity, Spec §FR-003, Edge Cases]
- [ ] CHK005 Is the difference between a change by the person and a filling by the program clear enough to decide each case? [Clarity, Spec §FR-005, §FR-006]
- [ ] CHK006 Is it stated which of typing and clicking wins, and when? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK007 Do the ledger's rule "a typed value wins over both" and the rule of the boxes agree in every case? [Consistency, Spec §US1, §US2]
- [ ] CHK008 Is the exception for a saved plan consistent with "filling changes no box"? [Consistency, Spec §FR-006]
- [ ] CHK009 Does the new line replace the sentence of MG-3985 without leaving two rules in force? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [ ] CHK010 Can each success criterion be counted? [Measurability, Spec §SC-001 to §SC-004]
- [ ] CHK011 Does each requirement have a scenario that would fail with today's behaviour? [Acceptance Criteria, Spec §US1, §US2]

## Scenario Coverage

- [ ] CHK012 Are the stop, its message and what isn't stored, started or sent defined for an unreadable key? [Coverage, Spec §FR-004, §SC-003]
- [ ] CHK013 Are a restart, a saved plan from the list and a second Compose with AI covered? [Coverage, Spec §US2, Edge Cases]
- [ ] CHK014 Is the reading of records from earlier versions specified? [Coverage, Spec §FR-009]

## Dependencies & Assumptions

- [ ] CHK015 Is it justified that a third value can't arise on the command line, and is that still tested as a shared rule? [Assumption, Spec §Assumptions, §FR-010]
- [ ] CHK016 Are the features that must be in first named? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the state of these boxes and does not change them.
