# Requirements Quality Checklist: no-op edits and register overlap note (MG-3752)

**Purpose**: Check that the no-op and overlap-note requirements are complete, clear and testable before tasks
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text satisfactory; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is "no-op edit" defined by an observable test (no note added, none removed)? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 Are all result fields that change for a no-op named (`source`, `source_sha256`, `unchanged`, trace `after_sha256`)? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK003 Is the overlap rule defined with its unit (per bar, by note onset) and its comparison (shared pitch between ranges)? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK004 Are both outputs of a new overlap specified (stderr line text and the `register_overlaps` field shape)? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 Is "new" overlap distinguished from an overlap the parent already had? [Clarity, Spec §FR-003, Edge Cases]
- [x] CHK006 Is the lane naming in the note (dialect lane codes) and the bar numbering (1-based) stated? [Clarity, Assumptions]
- [x] CHK007 Is the scope of compared lanes stated (pitched lanes only, drums excluded)? [Clarity, Edge Cases]

## Requirement Consistency

- [x] CHK008 Is the stderr note consistent with MG-3750's quiet-stderr rule (printed only when a new overlap exists)? [Consistency, Spec §US2 AS-2]
- [x] CHK009 Do FR-001 and FR-002 agree that only no-op edits change behaviour and existing tests keep passing? [Consistency, Spec §SC-003]
- [x] CHK010 Is chart-morph covered the same way as chart-write? [Consistency, Edge Cases, Spec §FR-001]

## Acceptance Criteria Quality

- [x] CHK011 Can AC-1 be measured by comparing SHA-256 values only? [Measurability, Spec §SC-001]
- [x] CHK012 Does AC-2 name the planted input (BASS section 2, +12) and the expected note content? [Measurability, Spec §SC-002]

## Edge Cases and Exceptions

- [x] CHK013 Is it stated that the note never changes the exit code or the written chart? [Edge Case, Spec §FR-005]
- [x] CHK014 Is the output bounded when many bars overlap (first bar plus a count)? [Edge Case, Spec §FR-004]

## Notes

- `/speckit-implement` reads these markers and does not change them.
