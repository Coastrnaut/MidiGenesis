# Overlap Refusal Checklist: Overlapping role tasks are refused on every route (MG-4768)

**Purpose**: Judge the quality of the requirements on cost, routes, ringing notes and songs that work today
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: Reviewer-owned. `[x]` means that the reviewer finds the requirement well written; it does not mean that the work is done.

## Requirement Completeness

- [ ] CHK001 Are all routes that run role tasks side by side named? [Completeness, Spec §SC-001]
- [ ] CHK002 Is it stated what must be true for a route that is added later? [Completeness, Spec §FR-001]
- [ ] CHK003 Is it defined which facts the refusal must name? [Completeness, Spec §FR-001]
- [ ] CHK004 Is it stated what may be stored when a whole song is refused? [Completeness, Spec §FR-002]

## Requirement Clarity

- [ ] CHK005 Is "overlap" defined for tasks without a part and for the whole song? [Clarity, Spec §Edge Cases]
- [ ] CHK006 Is the difference between a window's own bars and the bars a note rings into clear to a reader who doesn't know the code? [Clarity, Spec §FR-002, §FR-004]
- [ ] CHK007 Is "before any paid call" given as a number that can be counted? [Measurability, Spec §SC-001]

## Requirement Consistency

- [ ] CHK008 Do the refusal of a pair and the later run of a ringing window exclude each other in every case? [Consistency, Spec §FR-001, §FR-004]
- [ ] CHK009 Are the order and the codes of today's refusals consistent with MG-1259? [Consistency, Spec §FR-005]
- [ ] CHK010 Is the switch for tests consistent with the promise that no route goes round the check? [Consistency, Spec §FR-006]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are tasks that only read covered? [Coverage, Spec §FR-003]
- [ ] CHK012 Is a pair in a late stage of a song covered, after earlier stages would have been paid for? [Coverage, Spec §US1]
- [ ] CHK013 Is it stated how a result is treated that writes outside its declared bars? [Coverage, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK014 Can "shipped plans must not start being refused" be decided from a named set of songs? [Measurability, Spec §SC-002]
- [ ] CHK015 Is it defined with which results "composed exactly as before" is compared? [Measurability, Spec §FR-004, §SC-003]
- [ ] CHK016 Does a criterion show that each route's test finds the missing check? [Acceptance Criteria, Spec §SC-004]

## Dependencies & Assumptions

- [ ] CHK017 Is it said openly that no double charge is known? [Assumption, Spec §Background]
- [ ] CHK018 Is it said that the realisation route has no command or window today? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the state of the boxes and doesn't change it.
