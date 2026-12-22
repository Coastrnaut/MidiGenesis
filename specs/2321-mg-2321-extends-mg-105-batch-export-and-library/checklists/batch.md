# Batch Export Requirements Quality Checklist: take index and origin (MG-2321)

**Purpose**: Unit tests for the requirements of take traceability and origin-identical batch export
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirements-quality criterion met; it does not mean implementation is complete.

## Requirement Completeness

- [x] CHK001 - Are all three recorded values (take index, origin name, origin seed) named for every outcome? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the exact tag forms for the library entry specified? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the file compared for "origin identical" named, with the options that must match? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 - Is "take index" defined unambiguously (0-based batch position, no seed change)? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is "origin" defined as specific recorded values? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK006 - Are the MG-105 behaviours that must stay the same listed consistently with the existing contract (naming, duplicates, traversal, cancel, recovery, schema)? [Consistency, Spec §FR-004]
- [x] CHK007 - Is the treatment of refused and cancelled items consistent between FR-001, the stories and the clarifications? [Consistency]

## Acceptance Criteria Quality

- [x] CHK008 - Are the success criteria countable (6 of 6 mapped, 0 byte differences, exactly one tag hit)? [Measurability, Spec §SC-001..SC-003]
- [x] CHK009 - Is the planted revert (MG-105 behaviour) and its expected failure stated? [Acceptance Criteria, Spec §FR-005]

## Scenario and Edge Case Coverage

- [x] CHK010 - Are concurrency, duplicate names and cancellation covered by acceptance scenarios? [Coverage, Spec §US1]
- [x] CHK011 - Are commas in names, unsafe names and an empty batch covered? [Edge Case, Spec §Edge Cases]

## Dependencies and Constraints

- [x] CHK012 - Is it stated that the library stays in the Qt layer and the Qt-free core is untouched? [Dependency, Spec §Assumptions]
- [x] CHK013 - Is the unchanged schema version stated? [Constraint, Spec §FR-004]

## Notes

- Reviewed after generation, before analyze.
