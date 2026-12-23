# Tempo Offset Checklist: The bridge keeps its tempo change after a template (MG-3919)

**Purpose**: Unit tests for the requirements: the offset rule, the planted map, the cut and repeat cases, the unchanged MG-1585 test
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Is the offset defined from the placed section's start, for every placed copy? [Completeness, Spec §FR-001] — met: FR-001: from the start of each placed copy
- [x] CHK002 - Are both of the bridge's tempo changes (the drop and the return) given with bar and beat? [Completeness, Spec §US1/AC1] — met: US1/AC1: 84 BPM at bar 9 beat 3, 100 BPM at bar 12 beat 1
- [x] CHK003 - Is the template's section order, with the bars each section lands on, stated? [Completeness, Spec §US1/AC1] — met: US1/AC1: intro, verse, second verse, bridge at 13-16, closing verse at 17-20

## Requirement Clarity

- [x] CHK004 - Are the tolerances for tick and BPM stated? [Clarity, Spec §FR-001] — met: FR-001: within one tick, 0.01 BPM
- [x] CHK005 - Is the planted map defined exactly (which changes move and to which ticks)? [Clarity, Spec §US1/AC2, Clarifications] — met: US1/AC2 and Clarifications: the two bridge changes back to bar 9 beat 3 and bar 12

## Requirement Consistency

- [x] CHK006 - Do the return point "beat 1 of bar 12" (source) and "bar 16" (result) agree with a 4-bar shift? [Consistency, Spec §US1/AC1] — met: bar 9 -> 13 and bar 12 -> 16, both 4 bars; consistent
- [x] CHK007 - Does FR-004 (MG-1585 test unchanged) agree with the choice of a case in the same program? [Consistency, Clarifications] — met: Clarifications: without an argument the program runs its MG-1585 checks unchanged

## Scenario and Edge Case Coverage

- [x] CHK008 - Is it stated which test covers the repeat and cut edge cases? [Coverage, Spec §Edge Cases, Gap] — met: Edge Cases now name the MG-1585 test cases that cover repeat and cut (added in this review)
- [x] CHK009 - Is the single-tempo case and the unchanged source map required? [Coverage, Spec §FR-003, SC-003] — met: FR-003 and SC-003

## Acceptance Criteria Quality

- [x] CHK010 - Are SC-001..003 stated as counts? [Measurability, Spec §SC-001..003] — met: SC-001 1 of 1, SC-002 1 of 1, SC-003 one tempo point

## Dependencies and Assumptions

- [x] CHK011 - Is the dependency on MG-1585 stated with what changes if the case fails? [Assumption, Spec §Assumptions, Input] — met: Assumptions and Input: product code changes only if the case fails

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
