# Playable Notes Checklist: "Lower" and "higher" stay in the range of the instrument (MG-4148)

**Purpose**: Unit tests for the requirements: one rule for writing and checking, unchanged results, honest sentences
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[X]` means that a reviewer found the requirement good enough; it says nothing about the code.

## Requirement Completeness

- [ ] CHK001 Is the range for new notes defined for an instrument with its own entry, one without, and drums? [Completeness, Spec §FR-001, Edge Cases]
- [ ] CHK002 Is it stated which steering choices the range applies to? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK003 Is it stated what happens to notes that already lie outside the instrument? [Completeness, Spec §Edge Cases]
- [ ] CHK004 Is the treatment of actions made before this feature described? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK005 Is the narrowing by the role given as a number? [Clarity, Spec §FR-001]
- [ ] CHK006 Are the sentences for refused and unchanged alternatives given word by word? [Clarity, Spec §FR-006, FR-007]
- [ ] CHK007 Is "same as before" tied to something that can be compared? [Clarity, Spec §FR-003, FR-004]

## Requirement Consistency

- [ ] CHK008 Do the requirements for writing and for checking name the same rule? [Consistency, Spec §FR-002]
- [ ] CHK009 Are the statements on Drop C consistent with MG-4131? [Consistency, Spec §US1]
- [ ] CHK010 Is the unsteered case described the same way in requirements and assumptions? [Consistency, Spec §FR-004, Assumptions]

## Acceptance Criteria Quality

- [ ] CHK011 Can "stays playable" be measured by a count of cases and notes? [Measurability, Spec §SC-001, SC-002]
- [ ] CHK012 Can unchanged lead parts and unchanged plans be measured? [Measurability, Spec §SC-003, SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK013 Is the case covered in which the instrument leaves no room for "lower"? [Coverage, Spec §US1]
- [ ] CHK014 Is a mix of refused and unchanged alternatives covered? [Coverage, Spec §FR-007]
- [ ] CHK015 Is a small overlap of role and instrument covered? [Edge Case, Spec §Edge Cases]

## Dependencies & Scope

- [ ] CHK016 Are the dependency on MG-4131 and the points left out named? [Dependency, Spec §Assumptions, Out of Scope]
