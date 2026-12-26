# Requirements Quality Checklist: Metre and key rules

**Purpose**: Review of the written requirements before tasks
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

A tick means that the requirement is written well enough. It says nothing about the code. Reviewed by the feature agent, as
the project rules ask, right after the list was written; the note after each item gives the reason.

## Requirement Completeness

- [x] CHK001 - Is the beat defined for every metre, also for 5/8 and 7/8? [Completeness, Spec §FR-001, §Clarifications]
  - Three units in 6/8, 9/8, 12/8, else one.
- [x] CHK002 - Is it defined for chords as well as notes which key holds? [Completeness, Spec §FR-004, §FR-005]
  - Key at the place written to.

## Requirement Clarity

- [x] CHK003 - Is it stated where a beat is counted from? [Clarity, Spec §FR-001]
  - The bar's own start.
- [x] CHK004 - Is the size of a syncopation step given? [Clarity, Spec §FR-002]
  - A third or a half of the beat.

## Requirement Consistency

- [x] CHK005 - Does "old songs vary as before" agree with the new beat in 2/2? [Conflict, Spec §FR-006]
  - Only x/4 is promised; now said in the edge cases.

## Edge Case Coverage

- [x] CHK006 - Are two changes at one bar, copies over a change and scales without seven steps covered? [Edge Case, Spec §Edge Cases]
  - All listed.

## Acceptance Criteria Quality

- [x] CHK007 - Are the results counted over all operators? [Measurability, Spec §SC-003] (reader acac, 2026-12-23: wrong, ten counted, all promised; US3 AS1 narrowed 2026-12-23, open for the next reader) (gate 4c review 2026-12-25: second look: met, US3 scenario 1, Clarifications and SC-003 all speak of the ten recorded operators)
  - 66 of 66.

## Dependencies & Assumptions

- [x] CHK008 - Is it said that no claim about quality is made? [Assumption, Spec §Assumptions]
  - Yes.
