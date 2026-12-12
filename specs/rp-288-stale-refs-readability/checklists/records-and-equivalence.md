# Records and Equivalence Checklist: cleanup lane D

**Purpose**: Unit tests for the requirements on record preservation, equivalence checks, engineering asks, holdout and
protected paths
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer found the requirement-quality criterion met. Review by the lane agent, 2026-12-12.

## Requirement Completeness

- [x] CHK001 - Is the set of protected paths enumerated rather than referred to? [Completeness, Spec §FR-003] (fixed: list added)
- [x] CHK002 - Is the base commit for byte-identity named? [Completeness, Spec §SC-002] (fixed: 130dbf97c)
- [x] CHK003 - Are the fields of an engineering ask (file:line, change, acceptance) required? [Completeness, Spec §FR-007]
- [x] CHK004 - Are move-list reader counts required per path for both RP-330 and RP-708? [Completeness, Spec §FR-008]
- [x] CHK005 - Is a proposed status per item required with evidence? [Completeness, Spec §FR-009, §SC-006]

## Requirement Clarity

- [x] CHK006 - Are "living doc" and "record" defined so a line can be classed without judgement calls being hidden? [Clarity, Spec §Terms]
- [x] CHK007 - Is "stale reference" defined for both paths and commit ids? [Clarity, Spec §Terms]
- [x] CHK008 - Is "byte-identical output" defined to include both written files and printed lines? [Clarity, Spec §SC-003] (fixed)
- [x] CHK009 - Is the rule for "small" readability fixes stated? [Clarity, Spec §FR-005; Research D5]

## Requirement Consistency

- [x] CHK010 - Do the clarification on RP-291's map and FR-004 agree (verify here, map deletion to engineering)? [Consistency, Spec §Clarifications, §FR-004]
- [x] CHK011 - Do FR-002 (fix living docs) and FR-003 (records unchanged) avoid overlap through the living/record terms? [Consistency]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are false-positive classes (method names, placeholders, relative paths, gitignored folders, hash prefixes) listed? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is the case of a reference page read by a product check covered? [Edge Case, Spec §Edge Cases; Research D3]
- [x] CHK014 - Is the case of a script needing a binary or network covered? [Coverage, Spec §User Story 3, §SC-003]
- [x] CHK015 - Is the case of a script that overwrites a committed record during the check covered? [Edge Case; Quickstart step 3]

## Non-Functional: privacy and safety

- [x] CHK016 - Is the holdout rule stated as a requirement? [Coverage, Spec §FR-003a] (fixed)
- [x] CHK017 - Is "no file moved" measurable? [Measurability, Spec §SC-005; Quickstart step 5]
- [x] CHK018 - Is reading the private results repository limited to read-only listings with no file content opened? [Assumption, Spec §Clarifications; Research D7]
