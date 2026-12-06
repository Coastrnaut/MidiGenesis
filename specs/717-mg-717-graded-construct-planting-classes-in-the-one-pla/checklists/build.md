# Build Requirements Quality Checklist: Graded construct planting classes

**Purpose**: Merge-gate review of requirement quality for MG-717 (R6-145), build domain
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. `/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 Is each of the nine constructs given exactly one planted unit and an eligibility rule? [Completeness, Spec §FR-001, Plan §Design]
- [x] CHK002 Is the level rule stated for fraction constructs and for motif recurrence, including the rounding? [Completeness, Spec §FR-002]
- [x] CHK003 Are all label fields listed, including the construct-specific ones (changed, existing)? [Completeness, Spec §FR-004, data-model]
- [x] CHK004 Are the songs, seeds and level count of the level set named exactly? [Completeness, Spec §FR-007]
- [x] CHK005 Is the content and location of the freeze record and its deviation entry fields specified? [Completeness, Spec §FR-008, data-model]
- [x] CHK006 Are the error codes for an unknown construct and a bad level specified? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK007 Are "top voice", "bass" and "pitched track" defined? [Clarity, Spec §Assumptions, Plan §Design]
- [x] CHK008 Is "directly counted quantity" defined so that pre-existing repeats or fixed points cannot make the count differ from the label? [Clarity, Spec §Edge Cases, research.md]
- [x] CHK009 Is "metric header" defined precisely enough for an automatic include check? [Clarity, Spec §FR-005, Plan §Tests]
- [x] CHK010 Is "byte-identical" for level 0 defined (composition hash and SMF bytes)? [Clarity, Spec §US1-2]

## Requirement Consistency

- [x] CHK011 Are the label schema statements consistent between FR-004, the clarification on one schema, the plan and the data model? [Consistency]
- [x] CHK012 Is the MG-287 preset requirement consistent with preserving MG-287's prior outputs? [Consistency, Spec §FR-006, SC-005]
- [x] CHK013 Do the test names agree across spec, plan and quickstart? [Consistency, Spec §SC-006]

## Acceptance Criteria Quality

- [x] CHK014 Can every success criterion be decided by a named test without human judgement? [Measurability, Spec §SC-001..006]
- [x] CHK015 Is a planted label defect required so the recount check is shown to detect mismatches? [Measurability, Spec §US2-3]

## Scenario and Edge Case Coverage

- [x] CHK016 Are zero-eligible songs, meter changes and drum tracks addressed? [Coverage, Spec §Edge Cases]
- [x] CHK017 Is the change-after-freeze path (with and without a deviation entry) covered by acceptance scenarios? [Coverage, Spec §US3-1, US3-2]

## Non-Functional, Dependencies and Assumptions

- [x] CHK018 Are determinism, offline, Qt-free and no-copied-music constraints stated? [Non-Functional, Spec §FR-003, FR-010]
- [x] CHK019 Is a regeneration time bound stated for the level set? [Non-Functional, Plan §Technical Context]
- [x] CHK020 Are the holdout exclusion and the deferred studio command recorded as assumptions or decisions? [Assumption, Spec §Assumptions]
- [x] CHK021 Is line-ending handling for the hashed committed files specified? [Dependency, Plan §Technical Context]

## Notes

- Generated unticked; evaluated in step S4.1.
