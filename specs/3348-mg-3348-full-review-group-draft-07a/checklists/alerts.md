# Requirements Quality Checklist: originality alerts (MG-3348)

**Purpose**: Validate that the alert requirements are complete, clear and testable
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Are all five items (both passages, feature, reference set, threshold, stage) each required by an FR? [Completeness, Spec §FR-002..006]
- [x] CHK002 - Is the alert count rule (one per hit or run hit, report order) stated? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the content of the alert text line defined? [Completeness, Spec §FR-007, contract]

## Requirement Clarity

- [x] CHK004 - Is each feature name and its numbers defined? [Clarity, Spec §FR-003]
- [x] CHK005 - Are the limits on the stage name stated? [Clarity, Spec §FR-006]
- [x] CHK006 - Is "not located" behaviour defined without invented bars? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK007 - Do clarifications (modes, output key) agree with the FRs and the contract? [Consistency]
- [x] CHK008 - Is the default output unchanged consistently in US1-4, FR-008 and SC-003? [Consistency]

## Scenario and Edge Case Coverage

- [x] CHK009 - Are no-hit, no-source, both-rule and caller-set-threshold cases covered? [Coverage, Edge Cases]
- [x] CHK010 - Are refusal codes for a bad report or stage named? [Exception Flow, contract]

## Non-Functional

- [x] CHK011 - Are read-only, offline and no-merit-claim rules stated? [Spec §FR-009]

## Acceptance Criteria Quality

- [x] CHK012 - Do the success criteria name one planted fault per missing item? [Measurability, Spec §SC-002]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
