# Timebase Requirements Checklist: odd-meter map, common origin, one conductor (MG-1039)

**Purpose**: Unit tests for the requirements text of MG-1039
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfactory; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are the fixture's ppq, meters, tempos and their bars fully stated for the AC04 case? [Completeness, Spec §US1-1]
- [x] CHK002 Is the AC03 fixture (three tempos, three meters, six bars) fully stated? [Completeness, Spec §Clarifications]
- [x] CHK003 Are the conductor event kinds compared (and the ones excepted) listed? [Completeness, Spec §FR-001]
- [x] CHK004 Are the four tracks of the AC01 case named with their first and last bars? [Completeness, Spec §US2]
- [x] CHK005 Is the exact host note text specified? [Completeness, Spec §Clarifications, §FR-005]

## Requirement Clarity

- [x] CHK006 Are the hand values (bar ticks and seconds) given as numbers with a stated tolerance? [Clarity, Spec §US1-1, §FR-006]
- [x] CHK007 Is "common length" defined by a measurable file property? [Clarity, Spec §FR-003]
- [x] CHK008 Is the bar numbering base (1-based) stated for the new metadata field? [Clarity, Spec §FR-004]
- [x] CHK009 Is the rounding of non-integer tempos (90 BPM) stated? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK010 Do the hand values follow from the stated fixture (7/8 bar = 1680 ticks, bar 3 at 3360, bar 4 at 5280)? [Consistency, Spec §US1]
- [x] CHK011 Is the stems.json version decision consistent between Assumptions and the MG-1040 hand-off? [Consistency, Spec §Assumptions]
- [x] CHK012 Is "no SMF byte change" consistent with the product changes being text only? [Consistency, Spec §FR-009]

## Acceptance Criteria Quality

- [x] CHK013 Are all success criteria exact counts or percentages? [Measurability, Spec §SC-001..SC-004]
- [x] CHK014 Is a planted wrong value named for each check (note tick, stripped silence, meter bar)? [Measurability, Spec §FR-008]
- [x] CHK015 Is the negative "right metadata, wrong ticks" stated as a failing case? [Coverage, Spec §US1-3]

## Scenario and Edge Case Coverage

- [x] CHK016 Are empty and muted-excluded tracks addressed for alignment? [Edge Case, Spec §Edge Cases]
- [x] CHK017 Is the single-tempo 4/4 song (existing behavior) addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK018 Is the name/role mapping of stems covered? [Coverage, Spec §US2-4]

## Dependencies and Assumptions

- [x] CHK019 Are predecessors (MG-1010, MG-1038) and the S16 write order stated? [Dependency, Spec §Input]
- [x] CHK020 Is the host behavior kept as a pending human validation item, never asserted? [Assumption, Spec §Assumptions, §US3-2]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
- Review 2026-12-09: 20/20 met after one fix: CHK004 (US2-2 now names the four tracks with their bars).
