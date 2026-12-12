# Anytime Record Requirements Quality Checklist: regression refusals per iteration

**Purpose**: Unit tests for the requirements of MG-1257 (count definition, reporting surfaces, planted run)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 - Is the counted event named by its diagnostic code and step? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are all surfaces that show the count listed (record, run-end curve, `studio auto curve`)? [Completeness, Spec §FR-003, §Clarifications]
- [ ] CHK003 - Is the value for iteration 0 specified? [Completeness, Spec §FR-002]

## Requirement Clarity

- [ ] CHK004 - Is it stated whether a candidate breaking several constraints counts once or several times? [Clarity, Spec §Clarifications]
- [ ] CHK005 - Is "per iteration" (not cumulative) stated explicitly? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK006 - Are the count's exclusions (recurrence guard, selection refusal) consistent between FR-004, the edge cases and acceptance scenario 3? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK007 - Does each acceptance scenario name its CTest test? [Measurability, Spec §User Story 1]
- [ ] CHK008 - Is the planted failure (curve without the key) stated with how it is detected? [Measurability, Spec §User Story 1]
- [ ] CHK009 - Are the expected counts for the planted run stated as numbers? [Measurability, Spec §User Story 1, §SC-001]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Is an iteration that stops before the re-check covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK011 - Is a control run with refusals that are not regressions covered? [Coverage, Spec §User Story 1 scenario 3]

## Non-Functional and Dependencies

- [ ] CHK012 - Is it stated that loop behaviour (selection, staging, stop) is unchanged? [Non-Functional, Spec §FR-005]
- [ ] CHK013 - Is the dependency on the MG-758 re-check code documented as unchanged? [Dependency, Spec §Assumptions]
- [ ] CHK014 - Are offline/mock-only and 0 USD stated? [Non-Functional, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
