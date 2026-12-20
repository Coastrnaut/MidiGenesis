# Requirements Quality Checklist: tension-rank (MG-1439)

**Purpose**: Unit tests for the requirements (ranking definition, labels, CLI contract, tests)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the distance defined precisely (which bars, which aggregate)? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is the tie-break rule for equal distances specified? [Completeness, Spec Edge Cases]
- [ ] CHK003 - Is "note density" defined in measurable terms? [Completeness, Spec Assumptions]
- [ ] CHK004 - Are all exit codes and their causes listed? [Completeness, Spec §FR-008, contracts/tension-rank.md]

## Requirement Clarity

- [ ] CHK005 - Is the exact label text "not a quality measure" specified for every correlation? [Clarity, Spec §FR-004]
- [ ] CHK006 - Is the curve-to-bar alignment (bar 1 first) stated? [Clarity, Clarifications]
- [ ] CHK007 - Is numeric rounding of the output specified? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK008 - Is the representation of an unranked candidate consistent between data model and contract? [Consistency, data-model.md, contracts]
- [ ] CHK009 - Are the input limits (curve values, candidate count) the same in spec and contract? [Consistency, Spec Edge Cases, contracts]

## Acceptance Criteria Quality

- [ ] CHK010 - Does a success criterion cover the CAP fail condition (ranking unchanged when the curve changes)? [Measurability, Spec §SC-001]
- [ ] CHK011 - Is the no-improvement-claim requirement verifiable from the output text? [Measurability, Spec §SC-003, §FR-005]

## Scenario & Edge Case Coverage

- [ ] CHK012 - Are candidates with no pitched notes, shorter candidates and undefined correlations covered? [Edge Case, Spec Edge Cases]
- [ ] CHK013 - Are unreadable and invalid files covered? [Exception Flow, Spec Edge Cases]

## Non-Functional

- [ ] CHK014 - Is offline/read-only behaviour stated? [Non-functional, Spec §FR-007]
- [ ] CHK015 - Is it stated that no metric or CHART value changes? [Non-functional, Spec §FR-005]

## Notes

- `/speckit-implement` reads checklist state and does not change markers.
