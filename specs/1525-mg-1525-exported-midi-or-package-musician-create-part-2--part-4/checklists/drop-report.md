# Drop Report Per-File Requirements Quality Checklist: MG-1525

**Purpose**: Unit tests for the requirements of the per-file rule of the export drop report
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are all target file names a report item can carry listed? [Completeness, Spec §Key Entities]
- [x] CHK002 - Are the score-only and MIDI-only kinds listed in full, with the shared kind named? [Completeness, Spec §Clarifications, FR-002]
- [x] CHK003 - Is it stated which items are compared with the notes or events of their file, and against what? [Completeness, Spec §FR-003]
- [x] CHK004 - Is the unchanged format of the exported files and the report stated? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 - Is "names only its own events" made concrete (note-on at tick and pitch; key signature at tick)? [Clarity, Spec §FR-003]
- [x] CHK006 - Is the planted fault defined precisely (which item, which new target)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 - Is the edge case of one overlap listed under both the full file and its part file consistent with FR-001 (one target per item)? [Consistency, Spec §Edge Cases]
- [x] CHK008 - Are the acceptance scenarios consistent with the kind lists of the Clarifications? [Consistency, Spec §US1]

## Acceptance Criteria and Traceability

- [x] CHK009 - Does the ledger acceptance map to one named test? [Traceability, Spec §US1]
- [x] CHK010 - Are the success criteria exact counts or shares? [Measurability, Spec §SC-001..SC-004]
- [x] CHK011 - Does the planted song contain at least one item of each class (MIDI-only, score-only, shared)? [Coverage, plan R3]

## Edge Cases and Assumptions

- [x] CHK012 - Is the song-without-differences case addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is the assumption that no product change is needed tied to what happens if the proof fails? [Assumption, Spec §Assumptions]
- [x] CHK014 - Are the offline and no-audio constraints stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
