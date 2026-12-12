# Archive Explanation Requirements Quality Checklist: Diversity archive tested on planted near-copies

**Purpose**: Unit tests for the requirements of MG-1231 (archive decisions, merge reasons, per-class rates)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Are all decision values for a ranked candidate enumerated (kept, merged, archive_full, all_unknown)? [Completeness, Spec §FR-002]
- [x] CHK002 - Are both merge reasons and the rule that chooses between them specified? [Completeness, Spec §FR-003]
- [x] CHK003 - Is the content of an objective_vector_close explanation specified (distance, threshold, musical difference)? [Completeness, Spec §FR-004]
- [x] CHK004 - Are the per-class columns and rate formulas defined? [Completeness, Spec §FR-005, §User Story 3]
- [x] CHK005 - Is the planted class set (classes and counts) specified? [Completeness, Spec §User Story 3]

## Requirement Clarity

- [x] CHK006 - Is "near copy" quantified with a named similarity and a numeric threshold? [Clarity, Spec §FR-003, §Clarifications]
- [x] CHK007 - Is "close objective vectors" tied to the existing archive distance and threshold rather than a new term? [Clarity, Spec §User Story 1]
- [x] CHK008 - Is the transposition interval of the planted copy stated? [Clarity, Spec §User Story 2]

## Requirement Consistency

- [x] CHK009 - Is "the archive keep rule is unchanged" consistent across Assumptions, Edge Cases, Clarifications and SC-004? [Consistency]
- [x] CHK010 - Do the decision names agree between the spec, data model and contract? [Consistency, Spec §FR-002; data-model.md; contract]

## Acceptance Criteria Quality

- [x] CHK011 - Does every acceptance scenario name its CTest test and case? [Measurability, Spec §User Stories]
- [x] CHK012 - Does each behaviour criterion have a planted failure (bare explanation, keep-both filter)? [Measurability, Spec §SC-003]
- [x] CHK013 - Are jitter and re-voicing outcomes stated as measured rather than asserted, so the criteria stay objective? [Measurability, Spec §Assumptions]

## Edge Case Coverage

- [x] CHK014 - Is the case of a missing composition or empty fingerprint defined without imputation? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Are candidates never considered (archive full, all unknown) kept out of the drop counts? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is the label used for candidates without a class defined? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [x] CHK017 - Is the similarity disclaimer requirement stated (measurement, not a legal determination)? [Compliance, Spec §FR-006]
- [x] CHK018 - Are option validation errors and their code specified? [Exception Flow, Spec §FR-007]
- [x] CHK019 - Are Qt-free, offline and planted-only (no external material) constraints stated? [Non-Functional, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
