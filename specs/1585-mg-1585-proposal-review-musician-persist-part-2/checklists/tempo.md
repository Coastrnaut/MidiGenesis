# Template Tempo Requirements Checklist: MG-1585

**Purpose**: Requirements-quality review of tempo carried by arrangement templates
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-writing criterion met; it does not mean the work is done.

## Completeness

- [x] CHK001 - Is the starting tempo of every placed section defined? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Is the handling of repeats and of changes past the template section's end defined? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the original song's protection stated? [Completeness, Spec §FR-003]

## Clarity and Consistency

- [x] CHK004 - Is "same offset" defined in the song's bars (tick offsets under one meter)? [Clarity, Spec §Assumptions]
- [x] CHK005 - Do the notice requirements replace the old notice without contradiction? [Consistency, Spec §FR-005, Edge Cases]

## Acceptance and Coverage

- [x] CHK006 - Are SC-001..SC-003 countable from a fixture? [Measurability, Spec §SC]
- [x] CHK007 - Is the single-tempo case covered (no change)? [Coverage, Spec §FR-004]
- [x] CHK008 - Are material outside every section and duplicate boundary points covered? [Edge Case, Spec §Edge Cases, Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
