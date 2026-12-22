# Listing Requirements Quality Checklist: MG-1711

**Purpose**: Unit tests for the requirements of hiding an ungranted tool from the listing
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirements-quality criterion met; it does not mean the code is done.

## Completeness

- [x] CHK001 - Are both launch states (with and without the propose grant) given a listing requirement? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 - Is the behaviour of a call to the hidden tool specified? [Completeness, Spec §FR-003]
- [x] CHK003 - Are the tools that must stay listed named? [Completeness, Spec §User Story 1]

## Consistency

- [x] CHK004 - Is the call refusal consistent with the existing permission refusal (same capability named)? [Consistency, Spec §FR-003, §Clarifications]
- [x] CHK005 - Is "other servers unchanged" consistent with the plan's default-empty setting? [Consistency, Spec §FR-004]

## Coverage

- [x] CHK006 - Are the merge tools' existing grant rule and the general server addressed as edge cases? [Coverage, Spec §Edge Cases]
- [x] CHK007 - Is a planted variant defined with what makes it fail? [Coverage, Spec §User Story 1 scenario 4]

## Measurability

- [x] CHK008 - Are the success criteria countable? [Measurability, Spec §SC-001, §SC-002]
