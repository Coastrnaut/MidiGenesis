# Docs Metamodel Checklist: Docs metamodel

**Purpose**: Unit tests for the requirements of the docs metamodel (types, links, levels, ids, lifecycle, rule check,
fixtures, separation from the product build)
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are the mandatory fields listed for every one of the 7 record types, not only the shared ones? [Completeness, Spec §FR-006]
- [x] CHK002 - Is each of the 6 link types given its allowed start type, end type and count rule? [Completeness, Spec §FR-003]
- [x] CHK003 - Are the record types allowed at each level stated? [Gap, Spec §FR-004]
- [x] CHK004 - Are all rules that the check enforces listed, each with the fixture that proves it? [Completeness, Spec §FR-008, §FR-010]
- [x] CHK005 - Is the location of the metamodel file, the fixtures and the rule check named? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK006 - Is the id form stated so that it can be checked without regular expressions? [Clarity, Spec §FR-007]
- [x] CHK007 - Are the alias forms defined with an example of each? [Clarity, Spec §FR-007]
- [x] CHK008 - Is it stated which link types must not form cycles? [Clarity, Spec §FR-008]
- [x] CHK009 - Are the four verification categories named and is the effect of an exploratory-only verification stated? [Clarity, Spec §FR-005]
- [x] CHK010 - Are the exit codes and output form of the rule check stated? [Clarity, Gap]

## Requirement Consistency

- [x] CHK011 - Are the lifecycle words consistent between the clarifications, FR-006 and the edge cases, with ledger words refused? [Consistency, Spec §FR-006]
- [x] CHK012 - Is "one place" (FR-001) consistent with the docs configuration deriving its settings from the same file? [Consistency, Spec §FR-001]
- [x] CHK013 - Is the `supersedes` rule consistent between the edge cases and the link table? [Consistency]

## Acceptance Criteria Quality

- [x] CHK014 - Can SC-002 be measured by a fixed number of named negative fixtures? [Measurability, Spec §SC-002]
- [x] CHK015 - Is SC-005 (find the rules in under 2 minutes) stated so a reviewer can check it without a user study? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK016 - Is the empty-fixture case and the record with no level covered? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Are the files the rule check may and may not read (no holdout, ledgers or run folders) stated? [Coverage, Spec §Edge Cases]

## Dependencies and Assumptions

- [x] CHK018 - Is the separation from the product build (no CMake target, build, test-preset or gate step, no product reader) stated? [Dependency, Spec §FR-011]
- [x] CHK019 - Are the parked start, the hand-over to MG-1172 and MG-1173 and when acceptance is recorded stated? [Dependency, Spec §Assumptions]
