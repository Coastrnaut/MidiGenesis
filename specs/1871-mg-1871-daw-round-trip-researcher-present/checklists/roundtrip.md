# Round-Trip Report Checklist: MG-1871

**Purpose**: Unit tests for the requirements of the MIDI round-trip metrics report
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.
`/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [x] CHK001 - Is the MIDI file of the round trip identified as a specific existing export (format and options)? [Completeness, Spec §FR-002]
- [x] CHK002 - Is the reader used for the re-read song identified as the one an existing command uses? [Completeness, Spec §FR-002]
- [x] CHK003 - Are all fields of a row and of the block listed with their types? [Completeness, Spec §FR-003, §FR-004, data-model.md]
- [x] CHK004 - Is the behaviour without the option stated? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 - Is "changed" defined for every combination of known and unknown values? [Clarity, Spec §FR-003, §Edge Cases]
- [x] CHK006 - Is the text table's line format (header, number format, unknown, changed mark) exact? [Clarity, Spec §FR-010, Contract]
- [x] CHK007 - Is the row order defined? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK008 - Are the success criteria free of counts that would break when the metric registry grows? [Consistency, Spec §SC-001]
- [x] CHK009 - Do the "no file written" edge case and the plan's in-memory design agree? [Consistency, Spec §Edge Cases, Plan §Design]

## Acceptance Criteria Quality

- [x] CHK010 - Is an independent oracle named for both columns (separate export and metrics runs)? [Measurability, Spec §US1 scenario 3, §SC-002]
- [x] CHK011 - Is the planted self-comparison defined so the test must fail on it? [Measurability, Spec §FR-008, §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK012 - Is the refusal with --seeds specified with its exit code and timing (before computing)? [Coverage, Spec §FR-007]
- [x] CHK013 - Is a re-read failure of the exported bytes addressed? [Coverage, Spec §Edge Cases]
- [x] CHK014 - Is the exit code when metrics changed specified? [Coverage, Spec §FR-009]

## Dependencies and Assumptions

- [x] CHK015 - Is the exclusion of song marks from the round-trip file recorded as an assumption? [Assumption, Spec §Assumptions]
- [x] CHK016 - Is the "diagnostic, not quality" interpretation required in the output? [Dependency, Spec §FR-005]
