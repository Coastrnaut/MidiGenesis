# Metric and CLI Requirements Checklist: MG-2667

**Purpose**: Requirements quality of the graded timbre reading, its statuses and the `studio album timbre` contract
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are `exact`, `family` and `distance` each defined with numerator and denominator? [Completeness, Spec §User Story 1, §FR-001]
- [x] CHK002 Is "pitched part" defined, including the drum and no-notes exclusions? [Completeness, Spec §Edge Cases]
- [x] CHK003 Are all summary fields named with the tracks they are computed over? [Completeness, Spec §FR-002]
- [x] CHK004 Are the three statuses defined with the condition for each? [Completeness, Spec §FR-003, §Clarifications]

## Requirement Clarity

- [x] CHK005 Is "program family" defined precisely (16 groups of 8 programs)? [Clarity, Spec §Input notes]
- [x] CHK006 Is the value for a track with zero pitched parts stated (null, excluded from means)? [Clarity, Spec §Edge Cases]
- [x] CHK007 Is the false positive rate defined (numerator, denominator, where it is computed)? [Clarity, Spec §User Story 2, §Clarifications]

## Requirement Consistency

- [x] CHK008 Is the pitched-part definition consistent with the existing MG-695 palette check? [Consistency, Spec §Edge Cases, plan research R1]
- [x] CHK009 Is the "never changes album check" rule consistent with the command reading the same versions? [Consistency, Spec §FR-004, §Clarifications]

## Acceptance Criteria Quality

- [x] CHK010 Are the planted expectations numeric (1.0, 0.75, 0 of 5)? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK011 Is rerun identity stated as byte identity? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK012 Are refusals (no album, unknown token, Qt-free host) specified? [Coverage, contracts/studio-album-timbre.md, Spec §FR-005]
- [x] CHK013 Are duplicate palette programs addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional, Scope and Assumptions

- [x] CHK014 Is the reading labelled a descriptor and not a quality judgement? [Honesty, Spec §FR-004]
- [x] CHK015 Are offline and determinism constraints stated? [Non-Functional, Spec §FR-005]
- [x] CHK016 Are the residual ACs not built named as a proposed split? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state and does not change the markers.
