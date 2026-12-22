# Take History Requirements Quality Checklist: MG-2470

**Purpose**: Unit tests for the requirements of the retry take history (privacy, accounting, one-candidate rule,
read-only and back-compat, testability)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are all fields of a take (number, outcome, class, decision, counted cost, predecessor, retry actor) listed? [Completeness, Spec §FR-001] — met: FR-001 lists all of them
- [x] CHK002 - Is the source of take numbering stated so it cannot differ from MG-372? [Completeness, Spec §FR-002] — met: FR-002 "those of the MG-372 chain"
- [x] CHK003 - Is the error for an unknown task specified with a code? [Completeness, Spec §Edge Cases] — met: fourth edge case, ws.take_history.not_found
- [x] CHK004 - Are the JSON schema name and command-line form specified? [Completeness, Spec §FR-009] — met: FR-009

## Requirement Clarity

- [x] CHK005 - Is "counted cost" defined by the existing accounting rule rather than a new one? [Clarity, Spec §FR-003] — met: FR-003 "the journal's own counted amounts"
- [x] CHK006 - Is "retry actor" defined for automatic, person and unrecorded cases? [Clarity, Spec §FR-001, §FR-008] — met: FR-001 (automatic or person), FR-008 ("not recorded" when missing)
- [x] CHK007 - Are the proposal states named with the workspace's own vocabulary? [Clarity, Spec §FR-004] — met: FR-004 and the third clarification use the stored states
- [x] CHK008 - Is "take" distinguished from a recording take? [Clarity, Spec §Assumptions] — met: first assumption

## Requirement Consistency

- [x] CHK009 - Is the one-candidate rule stated per chain consistently in FR-004, FR-012 and the clarifications? [Consistency] — met: all three say per chain; a second candidate in one chain is FR-005
- [x] CHK010 - Are the read-only rule (FR-006) and "nothing applied before acceptance" (FR-007) consistent about who checks branch heads? [Consistency, Plan §Summary] — met: the reader never writes (FR-006); the test compares the heads (FR-007)

## Acceptance Criteria Quality

- [x] CHK011 - Is every success criterion measurable with a count or equality? [Measurability, Spec §SC-001..005] — met: counts, sums, a hash and one failing test
- [x] CHK012 - Is the planted fault "MG-372 reverted" defined precisely enough to make the acceptance test fail? [Measurability, Spec §SC-005, Research §R6] — met: SC-005 "successor attempts no longer linked"

## Scenario and Edge Case Coverage

- [x] CHK013 - Are exhausted, budget-refused and paused chains covered? [Coverage, Spec §Edge Cases] — met: first edge case
- [x] CHK014 - Are never-sent attempts covered with a zero count? [Coverage, Spec §Edge Cases] — met: second edge case
- [x] CHK015 - Are damaged (cyclic or over-long) chains covered without looping? [Edge Case, Spec §Edge Cases] — met: fifth edge case, ws.take_history.damaged_chain
- [x] CHK016 - Is the more-than-100-chains case covered with a visible truncation mark? [Edge Case, Spec §FR-012] — met: FR-012 and the second clarification
- [x] CHK017 - Is the two-candidates fault case covered with a defined report? [Exception Flow, Spec §FR-005] — met: FR-005 and US2 scenario 3

## Non-Functional Requirements

- [x] CHK018 - Is the privacy rule explicit that no prompt, response, key, credential or path appears in output? [Security, Spec §FR-010] — met: FR-010
- [x] CHK019 - Is a performance bound stated for the largest history? [Performance, Plan §Technical Context] — met: FR-013, 1 second for 100 chains of 10 takes
- [x] CHK020 - Are "no provider call, no spend, mocks not real models" stated for tests? [Constraint, Spec §FR-011] — met: FR-011

## Dependencies and Assumptions

- [x] CHK021 - Is the dependency on passed MG-372 (and MG-340/341) stated? [Dependency, Spec §Extends] — met: Extends and the first assumption
- [x] CHK022 - Is the studio panel marked as a split for the studio window slot? [Assumption, Spec §Notes] — met: Notes, MG-2470-gui
- [x] CHK023 - Is back-compat for older projects defined (one take, "not recorded" for missing fields)? [Coverage, Spec §FR-008] — met: FR-008 and US1 scenario 3

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
