# Export Requirements Checklist: MG-2276 length report and event streams

**Purpose**: Requirements quality for the opt-in length report, default byte identity, the stream comparison and the planted faults
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are all fields of the length block named with their units (ticks or 1-based bars)? [Completeness, Spec §FR-002]
- [x] CHK002 - Is the file the sounded span and end-of-track tick are read from named? [Completeness, Spec §Clarifications]
- [x] CHK003 - Is the printed CLI line specified field by field, including the value for missing data? [Completeness, Spec §FR-003]
- [x] CHK004 - Are the three kinds of stream change (changed, added, removed) defined? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 - Is "arranged length" defined, including its fallback when the song has no sections? [Clarity, Spec §Edge Cases]
- [x] CHK006 - Is stream equality defined (events, not bytes)? [Clarity, Spec §FR-004]
- [x] CHK007 - Is the bar that holds the sounded end defined for a note ending inside a bar? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK008 - Do the expected values of User Story 1 scenario 1 agree with the field definitions (lead, tail, end tick)? [Consistency, Spec §US1]
- [x] CHK009 - Is the routes scope (bundle and `export --length-report` only) consistent between FR-001, FR-003 and the Clarifications? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 - Can SC-002 (byte identity without the option) be measured against named goldens? [Measurability, Spec §SC-002]
- [x] CHK011 - Is each planted fault (block missing; untouched conductor change) tied to a named test? [Traceability, Spec §FR-006]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are the no-notes song, notes past the arranged end and differing track counts covered? [Coverage, Spec §Edge Cases]
- [x] CHK013 - Is the refusal of `--length-report` together with `--out` specified? [Coverage, Contract]

## Non-Functional and Constraints

- [x] CHK014 - Are the Qt-free, offline and no-provider constraints stated? [Constraint, Spec §FR-007]
- [x] CHK015 - Is determinism of the report (no paths, no time stamps) stated? [Gap]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
