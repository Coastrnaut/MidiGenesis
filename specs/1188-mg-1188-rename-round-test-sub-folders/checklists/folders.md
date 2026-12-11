# Folder Rename Requirements Checklist: round test sub-folders

**Purpose**: Unit tests for the requirements of MG-1188 (names, readers vs records, unchanged tests, map, pins, top-level folder guard, ratchet)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is implemented.

## Requirement Completeness

- [x] CHK001 - Are the new folder names for all five folders stated or referenced, so "purpose-named" is decided before implement? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the path map's file name consistent with the shared folder's `engineering-*` naming? [Consistency, Spec §FR-004, Clarifications]
- [x] CHK003 - Is the "live reader" vs "record" split defined by a stated rule that a person can repeat? [Clarity, Spec §FR-002, measurement note]
- [x] CHK004 - Are files added to the five folders after the measurement (for example MG-1184/1185 fixtures) covered? [Gap, Edge Case]

## Requirement Clarity

- [x] CHK005 - Is "130 files" stated as a measurement with its commit, with the rule for files added since? [Clarity, Spec §FR-001, §SC-003]
- [x] CHK006 - Is the FR-005 guard's folder test written as a plain comparison against MG-1184's word lists, and is it clear which folders it applies to before and after MG-1033? [Clarity, Spec §FR-005]
- [x] CHK007 - Is "lowered by the removed live lines and path rows" tied to a named measurement? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK008 - Does FR-005 ("MUST fail when any tests/r5..r8 folder exists") agree with the Assumption that the check starts in ratchet mode for those folders until MG-1033? [Conflict, Spec §FR-005, Assumptions]
- [x] CHK009 - Do SC-001 (5 sub-folders) and SC-004 (3 top-level folders) clearly separate this feature's work from MG-1033's? [Consistency, Spec §SC-001, §SC-004]
- [x] CHK010 - Do the pin rules in Clarifications, Edge Cases and FR-006 use the same reasons as MG-1184's published list? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK011 - Is SC-002 tied to a named preset with both count and sorted names? [Measurability, Spec §SC-002, §FR-003]
- [x] CHK012 - Is SC-003's "0 record files changed" measurable by a named check? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are expected-output fixtures that print their own path covered? [Coverage, Edge Cases]
- [x] CHK014 - Are CTest names from these folders excluded from renaming with the owner of their rename named (MG-1165)? [Coverage, Edge Cases]
- [x] CHK015 - Is the fixture-folder boundary with MG-1187 stated? [Coverage, Edge Cases]

## Dependencies and Assumptions

- [x] CHK016 - Are MG-1184, MG-1185, MG-1186 (map file) and MG-1033 named as dependencies with what each provides? [Dependency, Input]
- [x] CHK017 - Is the assumption that names follow MG-1033's layout reconciled with MG-1033 not having landed? [Assumption]
