# Report Lines Checklist: MG-3717

**Purpose**: Requirements-quality review of the per-section family scores and located lines before implementation
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text sound, not that the code is complete. Reviewed
autonomously by the feature agent against spec.md, plan.md and contracts/report-lines.md (lead's standing instruction).

## Requirement Completeness

- [x] CHK001 Is the section family score defined in terms of the song-level scoring? [Completeness, Spec §FR-001]
- [x] CHK002 Is the excerpt's content (notes, tempo, metre, chords, key) fully specified? [Completeness, Spec §FR-002, §Clarifications]
- [x] CHK003 Is the section map used by check and by score stated? [Completeness, Spec §FR-003]
- [x] CHK004 Are all JSON fields of section_families and low_sections listed? [Completeness, Spec §US2, data-model]

## Requirement Clarity

- [x] CHK005 Is "below the threshold" tied to the rules threshold and the family status? [Clarity, Spec §Clarifications]
- [x] CHK006 Is the tie rule for sections (earliest) and for terms (rules order) stated? [Clarity, Spec §FR-004, §Edge Cases]
- [x] CHK007 Is the direction word defined per term side? [Clarity, Spec §FR-004]
- [x] CHK008 Is the exact text line format, number format and the empty-terms wording given? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK009 Is "text lines for V4 only" consistent between US1, FR-005 and the clarifications? [Consistency]
- [x] CHK010 Do the contract and the data model agree with FR-005 and FR-006? [Consistency, contracts/report-lines.md]

## Acceptance Criteria Quality

- [x] CHK011 Is "exactly one line per low family and none for others" measurable? [Measurability, Spec §SC-001]
- [x] CHK012 Is the unchanged CHART measured on named data (165 parents)? [Measurability, Spec §SC-003]
- [x] CHK013 Is byte determinism required? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK014 Are families with no graded or known terms addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK015 Are MIDI inputs without a section map addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK016 Are empty sections addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK017 Is a null V1 score in the line addressed? [Edge Case, Spec §FR-005]

## Non-Functional, Dependencies, Assumptions

- [x] CHK018 Is the Qt-free core constraint and unchanged gate/verdict/exit behaviour stated? [Non-Functional, Spec §FR-007]
- [x] CHK019 Are the test data and evidence named? [Traceability, Spec §Assumptions]
- [x] CHK020 Is it stated that lines are locations only and never a score or gate? [Assumption, Spec §Assumptions]

## Notes

- Fixed during review: FR-004 tie order for terms (CHK006); Assumptions name the test data, evidence and offline rule (CHK019).
