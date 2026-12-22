# Schema Requirements Checklist: bundle schema lineage query (MG-3927)

**Purpose**: Requirement quality for the shape fields, extra fields, invalid objects and unchanged outputs
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met (the note names the section); it does not
mean implementation is complete.

## Requirement Completeness

- [ ] CHK001 Are all four lineage query fields named with their types? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the treatment of extra fields stated? [Completeness, Spec §FR-002]
- [ ] CHK003 Are the invalid objects that must match no shape named exactly? [Completeness, Spec §User Story 1 scenarios 2-3]

## Requirement Clarity

- [ ] CHK004 Is "matches exactly one shape" measurable per command? [Clarity, Spec §SC-001]
- [ ] CHK005 Is "a real output" defined (which commands, which input)? [Clarity, Spec §User Story 1 Independent Test, plan.md §Technical Context]

## Requirement Consistency

- [ ] CHK006 Is forbidding extra fields consistent with what the command writes and with recorded outputs? [Consistency, Spec §Assumptions]
- [ ] CHK007 Do the requirements leave the other five shapes unchanged, and is the compare shape's openness explained? [Consistency, Spec §FR-003, §Clarifications]

## Edge Case Coverage

- [ ] CHK008 Are an empty chain and a null `missing` addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK009 Is the depth of checking for chain items decided? [Edge Case, Spec §Clarifications]

## Outputs and Checks

- [ ] CHK010 Is it stated that no command output or recorded result changes? [Spec §FR-004, §SC-003]
- [ ] CHK011 Is the check required to fail on schema keywords it does not understand? [Spec §FR-005]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
