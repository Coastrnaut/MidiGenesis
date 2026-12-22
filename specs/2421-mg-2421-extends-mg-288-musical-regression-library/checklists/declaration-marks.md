# Declaration Marks Checklist: MG-2421

**Purpose**: Requirements quality review for carrying song declarations through song.mid
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement text sufficient; it does not mean implemented.

## Requirement Completeness

- [x] CHK001 Are all carried declaration names listed, with the song data each maps to? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 Is the position of a declaration in the file (track and time) specified? [Completeness, Spec §FR-001]
- [x] CHK003 Is the import behaviour for a valid mark stated (value restored unchanged)? [Completeness, Spec §FR-002]

## Requirement Clarity

- [x] CHK004 Are the value limits (length, forbidden characters) quantified? [Clarity, Spec §FR-003]
- [x] CHK005 Is the warning given for an ignored mark named? [Clarity, Spec §FR-003, Edge Cases]
- [x] CHK006 Is "the same verdict" defined by naming which exception checks are compared? [Clarity, Spec §SC-002, Clarifications]

## Requirement Consistency

- [x] CHK007 Do the user story, SC-002 and the clarifications agree on which checks rest on declarations? [Consistency, Spec §US1, §SC-002]
- [x] CHK008 Is the opt-in rule the same in FR-004, acceptance scenario 5 and the clarifications? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK009 Is each success criterion countable (n of n)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK010 Is the planted MG-288-state fault described precisely enough to build? [Measurability, Spec §FR-005]

## Edge Case Coverage

- [x] CHK011 Are duplicates, unknown names and foreign files without marks covered? [Coverage, Spec §Edge Cases]
- [x] CHK012 Is a song with no declarations covered (nothing written, nothing read)? [Coverage, Spec §US1 scenario 4]

## Non-Functional / Dependencies

- [x] CHK013 Is byte identity stated for exports without marks and songs without declarations? [Non-functional, Spec §FR-004, §SC-003]
- [x] CHK014 Is the dependency on MG-1527/MG-1532 song marks and MG-288 cases recorded as an assumption? [Assumption, Spec §Assumptions]

## Notes

- Reviewed by the feature agent before analyze; fixes made in spec.md where an item failed.
