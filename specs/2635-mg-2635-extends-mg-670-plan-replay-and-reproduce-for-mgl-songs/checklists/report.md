# Reproduce Report Requirements Checklist: MG-2635

**Purpose**: Unit tests for the requirements of the plan-saving decision in the reproduce report
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 - Are all fields of plan_saved_by listed? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the source of the operation and its fallback stated? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the output schema change required? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK004 - Is "same plan" defined (attached, equal plan hash)? [Clarity, Spec §Clarifications]
- [ ] CHK005 - Are carried_forward and complete defined? [Clarity, Spec §Edge Cases, data-model.md]

## Requirement Consistency

- [ ] CHK006 - Do the contract and data model use the same field names as FR-001? [Consistency]
- [ ] CHK007 - Is file-source behaviour consistent between FR-003 and scenario 4? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [ ] CHK008 - Is SC-001 tied to named versions in the test (import, apply, --revision)? [Measurability, Spec §SC-001]

## Scenario and Edge Coverage

- [ ] CHK009 - Are unreadable ancestor, walk bound and merge versions addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK010 - Is the older-version (--revision) case covered? [Coverage, Spec §US1 scenario 3]

## Non-Functional and Scope

- [ ] CHK011 - Are offline and read-only stated, and is the reason text stated as non-secret? [Non-Functional, Spec §FR-004, §Clarifications]
- [ ] CHK012 - Are ACs 2-8 and plan.replay excluded explicitly? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
