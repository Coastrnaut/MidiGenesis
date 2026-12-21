# Requirements Quality Checklist: One album id wherever the album shows up (MG-3038)

**Purpose**: Unit tests for the requirements on one album id in every place
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done. Every item was
reviewed against spec, plan and contract on 2026-12-21, before the analysis.

## Requirement Completeness

- [x] CHK001 - Are all places that must show the id listed? [Completeness, Spec §FR-002..FR-004]
- [x] CHK002 - Is it stated which branches show it and which do not? [Completeness, Spec §FR-002, Edge Cases]

## Requirement Clarity

- [x] CHK003 - Is the album id defined, and is it stated why it stays the same when the album changes? [Clarity, Spec §FR-001, Assumptions, Clarifications]
- [x] CHK004 - Is it clear that titles and names are never the id? [Clarity, Spec §Assumptions]

## Scenario and Edge Case Coverage

- [x] CHK005 - Are no album, no branches yet, earlier attempts and a copied workspace covered? [Coverage, Spec §Edge Cases]
- [x] CHK006 - Is the planted difference, both another id and none, required to be reported with the place? [Coverage, Spec §FR-005, §SC-002]

## Safety

- [x] CHK007 - Is it stated that nothing stored changes and that outputs without an album stay the same? [Safety, Spec §FR-006, §FR-007]

## Acceptance Criteria Quality

- [x] CHK008 - Is every criterion countable and tied to a named test, the studio window included? [Measurability, Spec §SC-001..SC-004]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
