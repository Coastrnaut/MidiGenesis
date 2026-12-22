# Proofs Requirements Checklist: MG-2473 Revision graph residuals

**Purpose**: Unit tests for the requirements writing of MG-2473
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met, not that it is built.
`/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [ ] CHK001 - Is "rival" defined precisely enough to compute the expected set by hand? [Completeness, Spec §Key Entities]
- [ ] CHK002 - Are all three source acceptance items mapped to a story and a test? [Traceability, Spec §Input]
- [ ] CHK003 - Is the comp-version parent rule (first parent = start head) stated? [Spec §FR-003]

## Requirement Clarity

- [ ] CHK004 - Is "rebuilds completely" defined measurably? [Clarity, Spec §Clarifications]
- [ ] CHK005 - Is "the restart rule" tied to its two outcomes? [Clarity, Spec §US3]

## Requirement Consistency

- [ ] CHK006 - Do the story priorities match the source (AC-3 marked as outside MG-377)? [Consistency]
- [ ] CHK007 - Is the planted case for AC-2 consistent with "immutable" (it shows a change is detected, not allowed)? [Consistency, Spec §US2]

## Acceptance Criteria Quality

- [ ] CHK008 - Does every story have a planted case and a named test? [Measurability]
- [ ] CHK009 - Is SC-001's count consistent with the scenarios listed? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Are argument order, no common ancestor and the one-answer control covered? [Edge Case, Spec §US1]
- [ ] CHK011 - Are the no-op comp and read-only recovery covered? [Edge Case]

## Non-Functional and Scope

- [ ] CHK012 - Is "no provider calls" made measurable? [Spec §FR-006]
- [ ] CHK013 - Is the scope of a fix (if a proof fails on the product) bounded? [Spec §Assumptions]
- [ ] CHK014 - Is it stated that stored projects are untouched? [Spec §FR-006]

## Notes

- Reviewed in a separate step after generation.
