# Checklist: parallels found by part, MG-5031

**Purpose**: are the requirements complete and clear?
**Created**: 2026-12-26

**Note**: the boxes belong to the outside reader; a tick means that the requirement is well written, not that the code works.

## Completeness and clarity

- [ ] CHK001 Is it defined when two parts can be followed? [Clarity, Spec §Clarifications]
- [ ] CHK002 Are direction, interval and "don't cross each other" all part of the rule? [Completeness, Spec §FR-001]
- [ ] CHK003 Is the mark defined for findings that need it and forbidden for others? [Clarity, Spec §FR-003]

## Consistency

- [ ] CHK004 Do the kept rates and the added findings fit together without a contradiction? [Consistency, Spec §FR-004, §User Story 2]
- [ ] CHK005 Is the border to MG-4190 and MG-4994 stated? [Conflict, Spec §The fault, §Edge Cases]
- [ ] CHK006 Is it stated that merges, AI proposals and AI runs stay as they are, and where that is decided? [Dependency, Spec §FR-006, §Assumptions]

## Edge cases and measures

- [ ] CHK007 Are doubled notes, chords in one part and a changing number of notes covered? [Coverage, Spec §Edge Cases, §Clarifications]
- [ ] CHK008 Can each success criterion be counted? [Measurability, Spec §SC-001 to §SC-003]
