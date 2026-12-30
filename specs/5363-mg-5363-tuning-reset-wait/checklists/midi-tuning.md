# MIDI Tuning Checklist: A key tuning is not used while another part plays its key (MG-5363)

**Purpose**: Are the requirements about the tuning and the report complete, clear and without contradiction?
**Created**: 2026-12-30
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader who didn't write the spec finds the requirement well written. It says nothing about the code.

## Requirement Completeness

- [ ] CHK001 Is the time in which a key tuning is in force defined with its start and its end? [Completeness, Spec §FR-001, Key Entities]
- [ ] CHK002 Are the notes of other parts and the notes of the same part both covered? [Completeness, Spec §FR-001]
- [ ] CHK003 Is it said what a refused note sounds like and where it is counted? [Completeness, Spec §FR-002]

## Requirement Clarity

- [ ] CHK004 Is it clear whether a note that starts exactly when the tuning is restored counts? [Clarity, Spec §FR-001, Edge Cases]
- [ ] CHK005 Is it clear which note of the same part counts, and which doesn't? [Clarity, Spec §FR-001 (b)]

## Requirement Consistency

- [ ] CHK006 Does FR-001 agree with points 1 and 2 of amendment 001 of MG-3916? [Consistency, Spec §Assumptions]
- [ ] CHK007 Do FR-003 and the note on changed bytes in the assumptions agree? [Consistency, Spec §FR-003, Assumptions]

## Acceptance Criteria Quality

- [ ] CHK008 Does each of SC-001 to SC-003 give counts that can be compared before and after? [Measurability, Spec §SC-001..003]

## Scenario Coverage

- [ ] CHK009 Is there a scenario in which the note must still be tuned by key, so that refusing too much is caught? [Coverage, Spec §User Story 1, 2]
- [ ] CHK010 Are the export versions without the wait covered? [Coverage, Spec §User Story 1, 4]

## Dependencies & Assumptions

- [ ] CHK011 Is it said that no new words reach the person? [Assumption, Spec §FR-002]
