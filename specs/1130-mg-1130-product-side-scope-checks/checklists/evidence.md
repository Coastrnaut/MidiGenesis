# Evidence Requirements Checklist: MG-1130 product-side scope checks

**Purpose**: Validate that the scope-check requirements are complete, exact and comparable with the oracle before tasks
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met.

## Requirement Completeness

- [x] CHK001 - Are N_base, N_scope and E_max each defined by a counting rule with the track match and region rule? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 - Is every kind of the closed list given with its targets and pass rule? [Completeness, Spec §FR-003, contracts/kit-check.md]
- [x] CHK003 - Are the refused inputs listed (N_base, N_scope, pass, unknown kind, missing track, partial bars)? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the result's new shape (scope_checks entries, checks object, key details) stated? [Completeness, Spec §FR-005, data-model.md]

## Requirement Clarity

- [x] CHK005 - Is the notes-per-bar comparison stated as exact integer arithmetic? [Clarity, contracts/kit-check.md]
- [x] CHK006 - Is the key method named with its options and its tie and undefined behaviour? [Clarity, research.md R2]
- [x] CHK007 - Is the bar length rule stated (first time signature, 4/4 default)? [Clarity, research.md R3]

## Requirement Consistency

- [x] CHK008 - Do the pitch_range-with-no-notes rule and MG-1132's later R14 rule avoid contradiction (this feature follows today's oracle)? [Consistency, Spec §Edge Cases]
- [x] CHK009 - Is the oracle left unchanged, so independence is not touched by this product change? [Consistency, plan Constraints]

## Acceptance Criteria Quality

- [x] CHK010 - Are the agreement criteria countable (0 disagreements, 4 of 4 key cases, 3 of 3 planted keys, 3 of 3 refusals)? [Measurability, Spec §SC-001..SC-003]
- [x] CHK011 - Is "typed values unchanged" measurable (0 changed expected values)? [Measurability, Spec §SC-004]

## Scenario Coverage

- [x] CHK012 - Are invalid and missing outputs covered (every check fails, R_scope = N_scope)? [Coverage, Spec §User Story 1]
- [x] CHK013 - Is the no-scope case covered (N_scope 0, E_max = N_base, not compared)? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Are the key cases G21a-d and their planted values in scope of the comparison? [Coverage, Spec §User Story 2]

## Dependencies & Assumptions

- [x] CHK015 - Are MG-1045, MG-1049 and MG-1102 named as the rules' sources and MG-1132 as out of scope? [Dependency, Spec §Assumptions]
- [x] CHK016 - Is the "no study claim cites S11-8 before pass" condition placed in PROTOCOL.md? [Assumption, Spec §FR-007]

## Ambiguities & Conflicts

- [x] CHK017 - Is the refusal's diagnostic code named, so a stale writer's file fails visibly? [Clarity, contracts/kit-check.md]
- [x] CHK018 - Are the three planted key values (relative minor, key-signature read, AS profile) named as values the product must not give? [Coverage, Spec §User Story 2]

## Notes

- Review 2026-12-21 (slot 1): every item evaluated against spec, plan, data model and contract; all met as written.
- Second pass (speckit-checklist run): CHK017-CHK018 appended and reviewed against the contract and spec; met.
