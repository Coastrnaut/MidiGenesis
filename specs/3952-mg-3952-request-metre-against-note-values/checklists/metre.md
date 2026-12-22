# Metre Checklist: MG-3952 note values and metres

**Purpose**: Quality of the requirements for note values, metres, the note and replay
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written. It does not mean that the work is done.

## Requirement Completeness

- [x] CHK001 Are the note words and the describing words listed in full? [Completeness, Spec §FR-002] - FR-002: ten note words, eleven describing words, published in contracts/metre.md
- [x] CHK002 Is it said what happens when a request holds a note value and a metre in either order? [Completeness, Spec §US1] - US1 scenarios 3 and 4 give both orders
- [x] CHK003 Is the genre word "waltz" covered for both readers? [Completeness, Spec §FR-005] - FR-005 names it; Edge Cases has "waltz with 1/8 hats"

## Requirement Clarity

- [x] CHK004 Is "note value" defined so that two readers of the spec class "6/8 arp" and "3/16 notes" alike? [Clarity, Spec §FR-001, §Edge Cases] - FR-001 gives the two conditions; the second edge case applies them to both examples
- [x] CHK005 Is the range of a metre given in numbers? [Clarity, Spec §FR-003] - FR-003: 1 to 32 over 2, 4, 8 or 16
- [x] CHK006 Is the place of the note stated for each command? [Clarity, Spec §FR-004] - FR-004: conflict line, else the list of words without effect

## Requirement Consistency

- [x] CHK007 Does the way to tell new from stored agree with MG-3948, also for a brief that MG-3948 marked? [Consistency, Spec §FR-006] - FR-006: a brief marked by MG-3948 keeps its metre rule
- [x] CHK008 Do the edge cases agree with FR-001 to FR-004? [Consistency, Spec §Edge Cases] - read one by one: 1/16-note, 1/8 bass line and closed hi-hats follow FR-001 and FR-002, 33/4 FR-004, two metres FR-003

## Acceptance Criteria Quality

- [x] CHK009 Can each success criterion be measured with a count? [Measurability, Spec §SC-001 to §SC-004] - table rows, 0 and 1, 20 of 20, 0 hashes
- [x] CHK010 Does each story name a fault that must be caught? [Measurability, Spec §US1 to §US4] - US1 scenario 4, US2, US3 and US4 scenario 1 each name one

## Scenario and Edge Case Coverage

- [x] CHK011 Are dates, ratios and ordinals ("12/25/2026", "50/50", "1/16th") covered? [Edge Case, Spec §Edge Cases] - third edge case
- [x] CHK012 Is it stated which source wins when a metre field or option is set? [Coverage, Spec §FR-007] - FR-007 first sentence

## Dependencies and Assumptions

- [x] CHK013 Is each reader that stays unchanged named? [Assumption, Spec §Assumptions] - Assumptions: the adherence reader; FR-007: field and option
- [x] CHK014 Is the difference from the ledger row recorded with its reason? [Assumption, Spec §Clarifications] - Clarifications, first answer, last sentence

## Notes

- `/speckit-implement` reads the state of this list; it does not change it.
