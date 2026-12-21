# Requirements Quality Checklist: Guide examples lint clean (MG-3792)

**Purpose**: Unit tests for the requirements of MG-3792 (scope, clean definition, prompt versioning)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied.

## Requirement Completeness

- [x] CHK001 - Are all documents that count as guides named explicitly? [Completeness, Spec §FR-001]
- [x] CHK002 - Is "complete example" defined so that fragments are excluded objectively? [Completeness, Spec §Clarifications]
- [x] CHK003 - Is the planted collision defined (which parts, same band, same section, expected rule)? [Completeness, Spec §FR-003]
- [x] CHK004 - Is the handling of an example that is not clean today specified (fix, no exemption)? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 - Is "0 warnings" defined including errors and skipped rules? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is the minimum number of examples quantified? [Clarity, Spec §SC-001]

## Requirement Consistency

- [x] CHK007 - Do FR-005 and SC-003 agree that the old reference and every prompt pin stay and that the corrected one is versioned? [Consistency]
- [x] CHK008 - Is the definition of clean consistent with MG-619's rule list (no rule changed)? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK009 - Are SC-001..003 objectively measurable? [Measurability]
- [x] CHK010 - Does each user story have Given/When/Then scenarios? [Acceptance Criteria]

## Edge Cases and Non-Functional

- [x] CHK011 - Are parse failures, missing documents and non-self-contained examples addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 - Is the offline, Qt-free constraint stated? [Non-Functional, Spec §FR-006]
- [x] CHK013 - Are failure reports required to name document and block? [Clarity, Spec §FR-002]
- [x] CHK014 - Is the boundary to lab notes (not guides) stated? [Scope, Spec §Assumptions]

## Appended 2026-12-20 (second checklist run)

- [x] CHK015 - Is a time bound for the whole check stated? [Non-Functional, Spec §SC-004]
- [x] CHK016 - Is the relation to MG-1258's guide-example check (same extraction, different property) documented? [Dependency, Spec §Context]

## Appended 2026-12-20 (lead decision on the examples)

- [x] CHK017 - Is the frozen reference named with its exact warnings, and is a change in either direction a failure? [Completeness, Spec §FR-007]
- [x] CHK018 - Is the MG-1723 expectation kept without editing that feature's spec? [Dependency, Spec §FR-008]

## Notes

- Reviewed against spec.md and plan.md on 2026-12-20; every item met; reviewed again after the lead decision of the same day.
