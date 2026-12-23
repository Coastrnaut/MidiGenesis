# Genre Requirements Quality Checklist: MG-4135 brief genre field accepts every style

**Purpose**: Unit tests for the requirements of the one style list, its four readers and the person's-way evidence
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality question satisfied; it says nothing about the implementation.
`/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [x] CHK001 Is "the program's style list" defined by what it contains and its order, not only by name? [Completeness, Spec §Clarifications, §Key Entities]
- [x] CHK002 Are all four readers that must use the list named? [Completeness, Spec §FR-005]
- [x] CHK003 Is the exact refusal text for an unknown style specified (what it names, separator, which ids)? [Completeness, Spec §FR-004, contracts/genre.md]

## Requirement Clarity

- [x] CHK004 Is the matching rule (id, letter case, display names) stated without room for two readings? [Clarity, Spec §FR-001, §Edge Cases]
- [x] CHK005 Is the position of "Not set" and the order of the studio's list specified? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK006 Do FR-001 (accept any id) and FR-006 (stored briefs keep their bytes) agree, given no stored brief named a style outside the ten? [Consistency, Spec §FR-001, §FR-006]
- [x] CHK007 Is the out-of-scope list (simple compose page, composer session, planner prompt, song templates) consistent between the spec and the plan? [Consistency, Spec §Assumptions, plan.md]

## Acceptance Criteria Quality

- [x] CHK008 Does every acceptance scenario name its planted fault? [Measurability, Spec §US1-US3]
- [x] CHK009 Are SC-001..SC-004 countable? [Measurability, Spec §SC]

## Scenario Coverage

- [x] CHK010 Is each way a person states a genre (file, command line, studio) required to have a check on that way? [Coverage, Gap, Spec §US1]
- [x] CHK011 Is the refusal of an empty genre kept as it is? [Coverage, Spec §Edge Cases]

## Dependencies and Assumptions

- [x] CHK012 Is the assumption that no style is added or removed recorded? [Assumption, Spec §Assumptions]
- [x] CHK013 Is the Qt-free placement of the list stated, with only the studio reading it from the window? [Dependency, plan.md §Constitution Check]

## Notes

- Judged one by one on 2026-12-22. Met as written: CHK001-009, 011-013. Fixed in the spec first, then ticked: CHK010 (SC-005, a check
  on each of the three ways).
