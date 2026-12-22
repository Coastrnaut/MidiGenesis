# Requirements Quality Checklist: MG-2940 reproduction leg records v2

**Purpose**: Validate the MG-2940 requirements before tasks
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion satisfied; `/speckit-implement` reads these markers
but does not change them.

## Requirement Completeness

- [x] CHK001 - Is every new record field named, typed and given its condition (always or only when not run)? [Completeness, Spec §FR-001, data-model.md]
- [x] CHK002 - Is every new refusal listed with its exit code and the promise that no record is written? [Completeness, Spec §FR-004, §FR-005]
- [x] CHK003 - Is the registration of the version-2 schema stated, with its file name? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK004 - Is the order of explanation causes stated so that exactly one sentence applies, consistent with the outcome rule order? [Clarity, Spec §FR-003, research.md R3]
- [x] CHK005 - Are both protocol header forms and the tolerance values (`none`, text, `not stated`) defined? [Clarity, Spec §FR-005, §Edge Cases]
- [x] CHK006 - Is the render kind mapping from each outcome defined? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK007 - Is version-1 byte identity stated and consistent with the tolerance rule applying to version-1 legs? [Consistency, Spec §FR-007, §Clarifications]
- [x] CHK008 - Is the not-run reason requirement consistent between the user story, FR-004 and the data model? [Consistency, Spec §US2, §FR-004]

## Scenario and Edge Coverage

- [x] CHK009 - Are the patched, inputs-missing and no-entry causes each covered by an acceptance scenario? [Coverage, Spec §US1.3]
- [x] CHK010 - Is a leg missing from a three-column protocol covered? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK011 - Is a planted fault named for the explanation, the not-run reason and the tolerance rule? [Measurability, Spec §SC-004]
- [x] CHK012 - Is the CTest that must pass named, with the two-run byte-equality requirement? [Measurability, Spec §SC-001]

## Scope

- [x] CHK013 - Is AC-2 (the real three-track audit) stated as out of scope with the reason and the proposed split? [Scope, Spec §Input, §Assumptions]
- [x] CHK014 - Are offline-only and no CHART, metric, song or golden change stated? [Constraint, Spec §FR-009]

## Notes

- Reviewed against spec.md, plan.md, data-model.md, research.md and the contract before `/speckit-analyze`.
