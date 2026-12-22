# Attribution Checklist: MG-2520 part 1

**Purpose**: Requirements quality for the three-way cost attribution and the cost per completed attempt
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the code is done.

## Requirement Clarity

- [x] CHK001 - Is each bucket defined by an observable property of an attempt row? [Clarity, Spec §FR-001, Clarifications]
- [x] CHK002 - Is the numerator of the cost per completed attempt defined (which buckets it sums)? [Clarity, Spec §FR-004]
- [x] CHK003 - Is "completed" defined (state and failure)? [Clarity, Spec §FR-004]
- [x] CHK004 - Is the rounding of the per-attempt figure stated? [Clarity, Clarifications]

## Requirement Completeness

- [x] CHK005 - Is the exclusion of released attempts from every bucket and the denominator stated? [Completeness, Spec §FR-002]
- [x] CHK006 - Is "unknown never zero" kept, with the lower-bound marking? [Completeness, Spec §FR-003, §FR-004]
- [x] CHK007 - Is the zero-completed case defined without a division? [Edge Case, Spec §US2 scenario 3]

## Acceptance Criteria Quality

- [x] CHK008 - Is the line format given exactly? [Measurability, Clarifications, §FR-005]
- [x] CHK009 - Is the planted two-bucket behaviour concrete enough to be refused? [Measurability, Spec §US1 scenario 2, §SC-003]

## Scope

- [x] CHK010 - Are quality alignment and the panel line named as a split part? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
