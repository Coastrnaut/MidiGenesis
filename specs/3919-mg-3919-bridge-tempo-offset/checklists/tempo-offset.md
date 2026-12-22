# Tempo Offset Checklist: The bridge keeps its tempo change after a template (MG-3919)

**Purpose**: Unit tests for the requirements: the offset rule, the planted map, the cut and repeat cases, the unchanged MG-1585 test
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 - Is the offset defined from the placed section's start, for every placed copy? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are both of the bridge's tempo changes (the drop and the return) given with bar and beat? [Completeness, Spec §US1/AC1]
- [ ] CHK003 - Is the template's section order, with the bars each section lands on, stated? [Completeness, Spec §US1/AC1]

## Requirement Clarity

- [ ] CHK004 - Are the tolerances for tick and BPM stated? [Clarity, Spec §FR-001]
- [ ] CHK005 - Is the planted map defined exactly (which changes move and to which ticks)? [Clarity, Spec §US1/AC2, Clarifications]

## Requirement Consistency

- [ ] CHK006 - Do the return point "beat 1 of bar 12" (source) and "bar 16" (result) agree with a 4-bar shift? [Consistency, Spec §US1/AC1]
- [ ] CHK007 - Does FR-004 (MG-1585 test unchanged) agree with the choice of a case in the same program? [Consistency, Clarifications]

## Scenario and Edge Case Coverage

- [ ] CHK008 - Is it stated which test covers the repeat and cut edge cases? [Coverage, Spec §Edge Cases, Gap]
- [ ] CHK009 - Is the single-tempo case and the unchanged source map required? [Coverage, Spec §FR-003, SC-003]

## Acceptance Criteria Quality

- [ ] CHK010 - Are SC-001..003 stated as counts? [Measurability, Spec §SC-001..003]

## Dependencies and Assumptions

- [ ] CHK011 - Is the dependency on MG-1585 stated with what changes if the case fails? [Assumption, Spec §Assumptions, Input]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
