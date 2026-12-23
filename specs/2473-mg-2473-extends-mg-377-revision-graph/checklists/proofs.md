# Proofs Requirements Checklist: MG-2473 Revision graph residuals

**Purpose**: Unit tests for the requirements writing of MG-2473
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion met, not that it is built.
`/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [x] CHK001 - Is "rival" defined precisely enough to compute the expected set by hand? [Completeness, Spec §Key Entities]
- [x] CHK002 - Are all three source acceptance items mapped to a story and a test? [Traceability, Spec §Input]
- [x] CHK003 - Is the comp-version parent rule (first parent = start head) stated? [Spec §FR-003]

## Requirement Clarity

- [x] CHK004 - Is "rebuilds completely" defined measurably? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is "the restart rule" tied to its two outcomes? [Clarity, Spec §US3]

## Requirement Consistency

- [x] CHK006 - Do the story priorities match the source (AC-3 marked as outside MG-377)? [Consistency]
- [x] CHK007 - Is the planted case for AC-2 consistent with "immutable" (it shows a change is detected, not allowed)? [Consistency, Spec §US2]

## Acceptance Criteria Quality

- [x] CHK008 - Does every story have a planted case and a named test? [Measurability]
- [x] CHK009 - Is SC-001's count consistent with the scenarios listed? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK010 - Are argument order, no common ancestor and the one-answer control covered? [Edge Case, Spec §US1]
- [x] CHK011 - Are the no-op comp and read-only recovery covered? [Edge Case]

## Non-Functional and Scope

- [x] CHK012 - Is "no provider calls" made measurable? [Spec §FR-006]
- [x] CHK013 - Is the scope of a fix (if a proof fails on the product) bounded? [Spec §Assumptions]
- [x] CHK014 - Is it stated that stored projects are untouched? [Spec §FR-006]

## Notes

- Review 2026-12-22: 14/14 ticked after fixes. CHK001: "rival" now defined (a common ancestor not an ancestor of
  another). CHK011: edge cases point to the MG-1611 and MG-359 tests kept in the regression set. CHK012: FR-006 says
  how 0 provider calls holds (no provider built, none held by the service).
