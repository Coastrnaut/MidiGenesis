# Planting Requirements Checklist: Varied-repeat planting (MG-1875)

**Purpose**: Review the requirements quality of the varied-repeat planter before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is the varied fraction stated as a parameter with its allowed range? [Completeness, Spec §FR-001]
- [x] CHK002 Is the number of varied notes defined from the fraction and N, with the rounding rule? [Completeness, Spec §FR-002, §Assumptions]
- [x] CHK003 Are all label fields named (requested fraction, N, V, achieved fraction, before/after notes)? [Completeness, Spec §FR-003]
- [x] CHK004 Is the kind of variation (what changes in a varied note and what stays) specified? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK005 Is "repeat notes" (N) defined, including which tracks count? [Clarity, Spec §Clarifications]
- [x] CHK006 Is the recount's rule for "varied" defined independently of the planter? [Clarity, Spec §Clarifications]
- [x] CHK007 Are the fixture levels listed as exact values? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 Is "no band" consistent between the acceptance, FR-004 and the label fields (no tolerance field)? [Consistency, Spec §FR-004]
- [x] CHK009 Is the rounding rule consistent between the scenarios and the assumptions? [Consistency, Spec §US1-2]

## Scenario and Edge Case Coverage

- [x] CHK010 Are fraction 0 and fraction 1 covered? [Coverage, Spec §US1-1, §SC-001]
- [x] CHK011 Are out-of-range fractions and a repeat with no pitched notes covered by named refusals? [Coverage, Spec §US1-4, §Edge Cases]
- [x] CHK012 Is the pass-through of the transplant's own refusals stated? [Coverage, Spec §US1-5]
- [x] CHK013 Is the top-of-range pitch case covered? [Edge Case, Spec §Edge Cases]

## Non-Functional

- [x] CHK014 Is determinism stated for output and label? [Spec §FR-005]
- [x] CHK015 Is it stated that the existing planted sets and lists stay unchanged, with a measurable outcome? [Spec §FR-006, §SC-003]
- [x] CHK016 Is a planted label defect named as something the check must catch? [Measurability, Spec §FR-007, §SC-002]

## Notes

- `/speckit-implement` reads checklist state; it does not change the markers.
