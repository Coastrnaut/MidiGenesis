# Pooling Requirements Checklist: Evidence backend check (MG-1222)

**Purpose**: Unit tests for the requirements of the no-pooling check
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is every way of pooling (mixed unit, wrong declared backend, shared arm, double placement, unassigned cell, unknown reference) named as its own rule with a code? [Completeness, Spec §FR-004..FR-007]
- [ ] CHK002 - Is the plan format (units, excluded, references) fully specified, including uniqueness of unit names? [Completeness, Spec §FR-003]
- [ ] CHK003 - Are the report fields (result, defects, per-arm counts, excluded, mock_cells, switched_cells) all listed? [Completeness, Spec §FR-009]

## Requirement Clarity

- [ ] CHK004 - Is "switched cell" defined precisely (one cell id with an attempt on each backend)? [Clarity, Spec §FR-009]
- [ ] CHK005 - Is "same arm" defined (byte-equal names)? [Clarity, Spec Assumptions]
- [ ] CHK006 - Is the order of checks (cell contract, plan shape, rules) and the order of listed defects stated? [Clarity, contracts/backend-check.md]

## Requirement Consistency

- [ ] CHK007 - Is the spec consistent with owner Q5 (no pooling switch anywhere), and is the difference from research v2 §4 stated? [Consistency, Spec Input, Clarifications]
- [ ] CHK008 - Are exit codes consistent between spec FR-008, edge cases and the contract (0 pass, 5 fail with report, 7 refusal without report)? [Consistency]
- [ ] CHK009 - Does the cell identity (`cell_id`, `attempt`) match MG-1221's uniqueness rule? [Consistency, Spec Clarifications]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Are the switched-line scenario and its excluded attempt-1 record covered? [Coverage, Spec US3]
- [ ] CHK011 - Are malformed plans (no units, empty unit, bad backend, missing reason) covered? [Edge Case, Spec Edge Cases]
- [ ] CHK012 - Is an invalid cell record covered as a refusal before any pooling rule? [Edge Case, Spec §FR-002]

## Non-Functional

- [ ] CHK013 - Are offline, no-env, no-credential and no-program constraints stated? [Security, Spec §FR-010]
- [ ] CHK014 - Is byte-identical output for the same input stated and measurable? [Measurability, Spec §SC-003]
- [ ] CHK015 - Are fixtures required to be synthetic and `mock: true`? [Assumption, Spec §FR-011]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
