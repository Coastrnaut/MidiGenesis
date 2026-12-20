# Requirements Quality Checklist: MIDI re-import as a candidate

**Purpose**: Unit tests for the requirements of MG-1452 (origin, counts, refusals, heads, privacy)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 Are both ways of finding the origin (named by the person, read from the export manifest) specified, including their order? [Completeness, Spec §FR-002]
- [x] CHK002 Is the behaviour defined when the manifest names a version of a different song? [Gap, Spec §FR-002]
- [x] CHK003 Are all six count categories named and each defined precisely enough to count by hand? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK004 Is every refusal (unreadable file, no origin, unknown origin, locked origin, unchanged) listed with the promise that nothing is stored? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 Is "changed note" distinguished from a removed plus an added note without ambiguity? [Clarity, Clarifications]
- [x] CHK006 Is the draft branch naming rule, including the numbering when a name is taken, unambiguous? [Clarity, Spec §FR-005]
- [x] CHK007 Is "never overwrites the current revision" stated as a checkable rule about branch heads? [Clarity, Spec §FR-001, SC-001]

## Requirement Consistency

- [x] CHK008 Do the spec, the plan and the contract agree on where the manifest is looked for and which member holds the version? [Consistency, contracts/reimport-candidate.md]
- [x] CHK009 Is the existing MG-1392 re-import kept unchanged, without conflict with the new behaviour? [Consistency, Spec §FR-006]

## Scenario and Edge Case Coverage

- [x] CHK010 Are two re-imports against one origin covered (two separate candidates)? [Coverage, Edge Cases]
- [x] CHK011 Is the handling of fields a MIDI file cannot hold (names, roles, articulations) specified so they are not counted? [Coverage, Edge Cases]

## Non-Functional Requirements

- [x] CHK012 Is it stated what of the file is recorded (file name and SHA-256 only, never the folder or full path)? [Privacy, Gap]
- [x] CHK013 Are the success criteria measurable without knowing the implementation? [Measurability, Spec §SC-001..003]

## Notes

- Reviewed right after generation; see the ticks and the spec fixes they caused.
