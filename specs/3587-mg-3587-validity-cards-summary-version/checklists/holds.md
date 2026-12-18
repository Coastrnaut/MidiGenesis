# Holds Checklist: New validity cards and summary version

**Purpose**: Requirements quality for the read-only check's holds 0-3 and their planted faults
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is each of the four holds stated as its own requirement with a named failure field? [Completeness, Spec §FR-001..FR-004]
- [x] CHK002 Is the exact set of files the renderer receives defined (only the files the fold index lists)? [Completeness, Spec §FR-001]
- [x] CHK003 Is what counts as a card-results file (and what does not) defined for the unlisted-file rule? [Completeness, Spec §FR-002]
- [x] CHK004 Are all three summary tables covered, including the redundancy table's different columns? [Completeness, Spec §FR-004]
- [x] CHK005 Is at least one planted fault required for each hold? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK006 Is "no number recomputed" made concrete (the shipped renderer renders, the check compares text)? [Clarity, Spec §FR-001]
- [x] CHK007 Is the mapping from a summary field ("relation X") to the card-results file stated? [Clarity, Spec §Clarifications]
- [x] CHK008 Is the "version string" of hold 3 defined, and its source in the kept version named? [Clarity, Spec §FR-004]
- [x] CHK009 Is the fixed commit for the kept version named (2f8f8241e)? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK010 Do the user stories, FRs and the plan name the same four holds and failure fields? [Consistency]
- [x] CHK011 Is SC-003's count (134 files) consistent with the registered-metric count in the data model (133 plus the index)? [Consistency, Spec §SC-003]

## Edge Case Coverage

- [x] CHK012 Is LF comparison stated for Windows CRLF checkouts? [Edge Case, Spec §Edge Cases]
- [x] CHK013 Is a clone without 2f8f8241e required to fail ("history missing"), not skip? [Edge Case, Spec §FR-003]
- [x] CHK014 Is a missing renderer required to fail where the tests are registered? [Edge Case, Spec §Clarifications]
- [x] CHK015 Are the empty tables' dash rows defined as skipped? [Edge Case, Spec §Edge Cases]

## Non-Functional and Dependencies

- [x] CHK016 Is the read-only rule stated, with the work folder named as the only write place? [Spec §FR-005]
- [x] CHK017 Is the hold-3 reading recorded as the lead's default open to a research amendment? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state and does not change the markers.
