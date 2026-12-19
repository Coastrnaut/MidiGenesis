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

## Added by the checklist step (2026-12-19)

- [x] CHK009 - Is the exact notice wording, and when it appears (only when at least one change is carried), specified? [Clarity, Spec §FR-005, Gap]
- [x] CHK010 - Is a tempo change exactly at a source section's end defined (the next section's starting tempo, not an interior change)? [Edge Case, Spec §FR-001, FR-002, Gap]
- [x] CHK011 - Is FR-001's "starts at its source tempo" consistent with SC-001's closing section back at 100 BPM after a ramp? [Consistency, Spec §FR-001, SC-001]
- [x] CHK012 - Is the cut case (template section shorter than its source) covered by FR-002's "not beyond the template section's end"? [Coverage, Spec §FR-002]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
