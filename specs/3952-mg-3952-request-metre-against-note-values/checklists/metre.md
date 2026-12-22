# Metre Checklist: MG-3952 note values and metres

**Purpose**: Quality of the requirements for note values, metres, the note and replay
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written. It does not mean that the work is done.

## Requirement Completeness

- [ ] CHK001 Are the note words and the describing words listed in full? [Completeness, Spec §FR-002]
- [ ] CHK002 Is it said what happens when a request holds a note value and a metre in either order? [Completeness, Spec §US1]
- [ ] CHK003 Is the genre word "waltz" covered for both readers? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK004 Is "note value" defined so that two readers of the spec class "6/8 arp" and "3/16 notes" alike? [Clarity, Spec §FR-001, §Edge Cases]
- [ ] CHK005 Is the range of a metre given in numbers? [Clarity, Spec §FR-003]
- [ ] CHK006 Is the place of the note stated for each command? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK007 Does the way to tell new from stored agree with MG-3948, also for a brief that MG-3948 marked? [Consistency, Spec §FR-006]
- [ ] CHK008 Do the edge cases agree with FR-001 to FR-004? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK009 Can each success criterion be measured with a count? [Measurability, Spec §SC-001 to §SC-004]
- [ ] CHK010 Does each story name a fault that must be caught? [Measurability, Spec §US1 to §US4]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are dates, ratios and ordinals ("12/25/2026", "50/50", "1/16th") covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 Is it stated which source wins when a metre field or option is set? [Coverage, Spec §FR-007]

## Dependencies and Assumptions

- [ ] CHK013 Is each reader that stays unchanged named? [Assumption, Spec §Assumptions]
- [ ] CHK014 Is the difference from the ledger row recorded with its reason? [Assumption, Spec §Clarifications]

## Notes

- `/speckit-implement` reads the state of this list; it does not change it.
