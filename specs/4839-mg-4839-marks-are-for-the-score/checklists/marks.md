# Marks Checklist: STACCATO, ACCENT and MARCATO are described as marks for the score

**Purpose**: Tests whether the requirements on the texts, the note and the unchanged sound are complete, clear and consistent
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: This checklist belongs to the reviewer. `[x]` means the reviewer found the requirement well written. It doesn't mean that work is done.

## Requirement Completeness

- [ ] CHK001 Are all places named that describe a mark to a person or an AI model? [Completeness, Spec §FR-001, §FR-006]
- [ ] CHK002 Are the functions that really shorten notes named, with what happens to their texts? [Completeness, Spec §Background]

## Requirement Clarity

- [ ] CHK003 Is "mark" defined, and is it stated that NORMAL isn't one? [Clarity, Spec §Words used]
- [ ] CHK004 Is the number of notes stated for several marks in several patches? [Clarity, Spec §FR-003]
- [ ] CHK005 Is it stated which exports do use the mark? [Clarity, Spec §Background]

## Requirement Consistency

- [ ] CHK006 Do FR-002 and User Story 3 agree on when the texts must be written anew? [Consistency, Spec §FR-002]
- [ ] CHK007 Does FR-006 agree with the shared version of MG-4837 and MG-4867? [Consistency, Spec §Assumptions]

## Scenario and Edge Case Coverage

- [ ] CHK008 Are a region mark, a plan with errors and a plan made from a MIDI file covered? [Coverage, Spec §Edge Cases]
- [ ] CHK009 Is it stated where `validate` gives the note and where it doesn't? [Coverage, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK010 Can SC-001 to SC-003 each be decided by a comparison or a count? [Measurability, Spec §SC-001 to SC-003]

## Notes

- `/speckit-implement` reads the state of this list and doesn't change it.
