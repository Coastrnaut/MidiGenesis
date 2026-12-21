# Requirements Quality Checklist: Section labels and the boundaries the notes show (MG-2992)

**Purpose**: Unit tests for the requirements on the report on section labels and boundaries
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done. Every item was
reviewed against spec, plan and contract on 2026-12-21, before the analysis.

## Requirement Completeness

- [x] CHK001 - Is it stated what every section line must show, with or without a boundary? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 - Are the reasons for "unknown" listed? [Completeness, Spec §FR-005]
- [x] CHK003 - Are changes that no section names required in the report? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK004 - Is "derived from the notes" defined by what may not be read? [Clarity, Spec §FR-003]
- [x] CHK005 - Is the distance at which a change still belongs to a section given as a number? [Clarity, Spec §FR-004]
- [x] CHK006 - Is it stated what counts as a change and what is not noticed? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK007 - Do the three ledger criteria map to the same requirements without contradiction? [Traceability, Spec §Input, §FR-001, §FR-002, §FR-007]

## Scenario and Edge Case Coverage

- [x] CHK008 - Are no sections, no notes, a short song, the first section and two sections near one change covered? [Coverage, Spec §Edge Cases]

## Truthfulness

- [x] CHK009 - Is it ruled out that the planned bar is shown as if it had been found? [Honesty, Spec §US1, §FR-002, §FR-007]
- [x] CHK010 - Is it stated that no accuracy on unseen music is claimed? [Honesty, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK011 - Is every criterion countable and tied to a named test? [Measurability, Spec §SC-001..SC-004]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
