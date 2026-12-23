# Plan Integrity Checklist: MG-2441

**Purpose**: Requirements-quality review of the read-only plan view, MG-328's no-recompile rule, byte-identity and matching
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text to meet the criterion; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are the fields of each listed section difference (name, plan bars, song bars) and their order specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the content of the updated plan text bounded to the changed section lengths only? [Completeness, Spec §FR-002, §SC-002]
- [x] CHK003 - Are the new `studio plan show` field names and their presence rule specified? [Completeness, Spec §FR-004, contracts/plan-show-section-lengths.md]

## Requirement Clarity

- [x] CHK004 - Is the section matching rule (by name, first song section) stated without ambiguity? [Clarity, Spec §Clarifications, §Assumptions]
- [x] CHK005 - Is it clear which screens show the fields in this feature and which are a follow-up? [Clarity, Spec §FR-005, §Clarifications]

## Requirement Consistency

- [x] CHK006 - Is the read-only rule (FR-003) consistent with MG-328's "no recompile over hand edits" and explicit compile? [Consistency, Spec §FR-003, §Clarifications]
- [x] CHK007 - Is byte-identity for views without differences consistent across the core view and the CLI? [Consistency, Spec §FR-004, scenario 3]

## Acceptance Criteria Quality

- [x] CHK008 - Is a planted fault (the MG-328 view without the new fields) defined and expected to fail? [Measurability, Spec §FR-006, §SC-004]
- [x] CHK009 - Are counts given for the planted song (2 sections, 2 changed lines, 0 versions added)? [Measurability, Spec §SC-001..SC-003]

## Scenario and Edge Case Coverage

- [x] CHK010 - Are attached and no-plan views covered as unchanged? [Coverage, Spec scenario 4]
- [x] CHK011 - Are renamed, removed and added sections addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK012 - Is the case of an updated plan that would not validate addressed? [Edge Case, Spec §Edge Cases, §FR-002]

## Non-Functional and Assumptions

- [x] CHK013 - Are offline, Qt-free core and no new diagnostic code stated? [Non-Functional, Spec §FR-007]
- [x] CHK014 - Is the assumption that section edits keep labels documented? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state; it does not change the markers.
