# Limit Naming and Advice Checklist: A song stopped by a usage limit is named so

**Purpose**: Are the requirements about naming, advice and old records complete and clear?
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the outside judge finds the requirement well written. The writer ticks nothing.

## Requirement Completeness

- [ ] CHK001 Is each shape of a limit listed for pinned and alias arms, with the proof or its absence? [Completeness, Spec §Facts] (reopened 2026-12-31: FR-003 has a new sentence on a line that can't be read)
- [ ] CHK002 Are all places that show an advice named? [Completeness, Spec §FR-006]
- [x] CHK003 Is it defined what is kept and named when several answers came? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK004 Is a usage limit told apart from the length limit and the server throttle? [Clarity, Spec §Edge Cases]
- [x] CHK005 Is the cost of a second send said without promising that the first was free? [Clarity, Spec §Visible wording]
- [x] CHK006 Is read code told apart from tested behaviour? [Clarity, Spec §Facts]

## Requirement Consistency

- [ ] CHK007 Do MG-4725 and this feature agree on a limit without a result line? [Consistency, Spec §FR-003]
- [x] CHK008 Do the holds of MG-4047 stay in every requirement? [Consistency, Spec §FR-009]
- [x] CHK009 Is the choice against a hold before the weekly reset stated with its reason? [Assumption, Spec §Clarifications]

## Scenario Coverage

- [x] CHK010 Is the conflict between an ended continuation and a limit decided? [Coverage, Spec §FR-002]
- [x] CHK011 Are missing and unreadable old streams decided? [Edge Case, Spec §US3]
- [x] CHK012 Is a reset time in the past decided? [Edge Case]

## Measurability

- [ ] CHK013 Has every acceptance scenario a test and a planted fault? [Measurability, Spec §Tests and planted faults]
- [x] CHK014 Can "no byte changes" be measured? [Measurability, Spec §SC-003]

## Notes

- `/speckit-implement` reads these boxes and doesn't change them.
- Ticked from the outside judge's report on 4cb6e1dc69 (MidiGenesis-tmp/judge-uncertain/4745.md, "Boxes: limits.md"). CHK002, CHK007 and CHK013 were not met there;
  the spec was repaired afterwards, and they wait for the judge's second reading.
