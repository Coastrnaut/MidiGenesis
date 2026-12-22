# Requirements Quality Checklist: MG-2472 critique loop review

**Purpose**: Unit tests for the requirements of the read-only review (completeness, clarity, edge cases, offline rules)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it is not an implementation status.

## Requirement Completeness

- [x] CHK001 Is the cadence point defined for songs with and without sections? [Completeness, Spec §FR-001]
- [x] CHK002 Is "mapped" defined (which chord events count for a bar)? [Completeness, Spec §Edge Cases]
- [x] CHK003 Are the fields of every rejected-round entry listed? [Completeness, Spec §FR-003]
- [x] CHK004 Are all reopen refusals named with error codes? [Completeness, Spec §US3]
- [x] CHK005 Is the not-built part recorded as a proposed split with reasons? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [x] CHK006 Is "same kind" for superseding defined, including kind Other? [Clarity, Spec §FR-002]
- [x] CHK007 Is "changed" for a chromatic note defined (pitch, start, duration, removal)? [Clarity, Spec §FR-006]
- [x] CHK008 Is the key used for "out of key" stated, with a default? [Clarity, Spec §Clarifications]
- [x] CHK009 Is "unheard" defined as the status of a rolled-back round? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK010 Do hard-constraint rules in US2 and FR-002 agree (conflict, both chosen)? [Consistency]
- [x] CHK011 Does "never applied without approval" agree with the reopen result in the clarifications? [Consistency, Spec §FR-004]

## Scenario and Edge Case Coverage

- [x] CHK012 Are empty inputs covered (no rounds, no constraints, no chords)? [Coverage, Spec §Edge Cases]
- [x] CHK013 Are drum tracks excluded from chromatic edits? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Is chromaticism `none` without ids covered? [Edge Case, Spec §US5]

## Non-Functional and Dependencies

- [x] CHK015 Are offline, read-only and Qt-free rules stated? [Non-Functional, Spec §FR-007]
- [x] CHK016 Is it stated that MG-374 records and behaviour do not change? [Dependency, Spec §FR-007]
- [x] CHK017 Can every success criterion be measured by named tests or a plant? [Measurability, Spec §SC-001..003]

## Notes

- `/speckit-implement` reads this checklist's state; it does not change the markers.
