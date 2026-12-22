# Staging Checklist: MG-3316

**Purpose**: Requirements quality for the parse/realisation staging and the default label
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Completeness

- [x] CHK001 - Are the three compared values (brief, plan header, song) named for each of key, tempo and metre? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the location of each stage stated (plan header; song location with evidence)? [Completeness, Spec §FR-002, FR-003]
- [x] CHK003 - Is every label (honoured, coincidental default, unknown, mismatched, not estimable) defined with its condition? [Completeness, Key Entities, data-model]

## Clarity

- [x] CHK004 - Is key equality defined (tonic pitch class and mode)? [Clarity, Clarifications]
- [x] CHK005 - Are the tempo and metre agreement rules stated and the same as MG-1054's? [Clarity, Edge Cases]

## Consistency

- [x] CHK006 - Is it stated that MG-1054's findings and output stay unchanged? [Consistency, Spec §FR-006, SC-002]
- [x] CHK007 - Is "coincidental default" kept distinct from "honoured" in every place it appears? [Consistency, Spec §FR-004, FR-005]

## Coverage

- [x] CHK008 - Are the cases both stages wrong, notes not estimable and unstated-with-mismatch covered? [Edge Case, Edge Cases]
- [x] CHK009 - Does each draft acceptance row have its failing reporter named? [Coverage, US1-US3, SC-001]

## Notes

- `/speckit-implement` reads this state; it does not change markers.
