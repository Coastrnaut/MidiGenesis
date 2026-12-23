# Playable Notes Checklist: "Lower" and "higher" stay in the range of the instrument (MG-4148)

**Purpose**: Unit tests for the requirements: one rule for writing and checking, unchanged results, honest sentences
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[X]` means that a reviewer found the requirement good enough; it says nothing about the code.

## Requirement Completeness

- [X] CHK001 Is the range for new notes defined for an instrument with its own entry, one without, and drums? [Completeness, Spec §FR-001, Edge Cases]
  - FR-001 for an own entry; Edge Cases name "without an entry" and drums
- [X] CHK002 Is it stated which steering choices the range applies to? [Completeness, Spec §FR-001, Clarifications]
  - FR-001 "with any steering choice"; the first clarification gives the reason
- [X] CHK003 Is it stated what happens to notes that already lie outside the instrument? [Completeness, Spec §Edge Cases]
  - Edge Cases and the fourth clarification: they stay, new notes go to the nearest place in the range
- [X] CHK004 Is the treatment of actions made before this feature described? [Completeness, Spec §Clarifications]
  - second clarification and the last edge case: candidates keep their notes

## Requirement Clarity

- [X] CHK005 Is the narrowing by the role given as a number? [Clarity, Spec §FR-001]
  - FR-001: "share an octave or more"; the contract says 12 semitones
- [X] CHK006 Are the sentences for refused and unchanged alternatives given word by word? [Clarity, Spec §FR-006, FR-007]
  - FR-006 and FR-007 quote the sentences; US2/2 quotes the unchanged one
- [X] CHK007 Is "same as before" tied to something that can be compared? [Clarity, Spec §FR-003, FR-004]
  - fixed on review: lead parts (SC-003) and plans (SC-004) had a comparison, the unsteered case had none; SC-006 added

## Requirement Consistency

- [X] CHK008 Do the requirements for writing and for checking name the same rule? [Consistency, Spec §FR-002]
  - FR-002 says so, FR-001 names the range of MG-4131
- [X] CHK009 Are the statements on Drop C consistent with MG-4131? [Consistency, Spec §US1]
  - US1/3 says down to C2 (36), the guitar low of Drop C in MG-4131
- [X] CHK010 Is the unsteered case described the same way in requirements and assumptions? [Consistency, Spec §FR-004, Assumptions]
  - FR-004 "the same as before"; Assumptions add that a rare refusal stays possible there and why

## Acceptance Criteria Quality

- [X] CHK011 Can "stays playable" be measured by a count of cases and notes? [Measurability, Spec §SC-001, SC-002]
  - 30 cases, 0 refusals, 100% of the notes
- [X] CHK012 Can unchanged lead parts and unchanged plans be measured? [Measurability, Spec §SC-003, SC-004]
  - 50 of 50 notes and the same music of the committed plans

## Scenario and Edge Case Coverage

- [X] CHK013 Is the case covered in which the instrument leaves no room for "lower"? [Coverage, Spec §US1]
  - US1/2: keeps to the instrument and says "not reached"
- [X] CHK014 Is a mix of refused and unchanged alternatives covered? [Coverage, Spec §FR-007]
  - FR-007 with its sentence
- [X] CHK015 Is a small overlap of role and instrument covered? [Edge Case, Spec §Edge Cases]
  - Edge Cases: less than an octave, the instrument counts

## Dependencies & Scope

- [X] CHK016 Are the dependency on MG-4131 and the points left out named? [Dependency, Spec §Assumptions, Out of Scope]
  - Assumptions name MG-4131; Out of Scope names two points

## Notes

Reviewed item by item on 2026-12-22: 16 of 16 met after one change to spec.md (CHK007, SC-006 added).
