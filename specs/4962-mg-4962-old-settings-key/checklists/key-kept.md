# Key Kept Checklist: An old settings file never costs a Claude key

**Purpose**: Unit tests of the requirements for what happens to an old key at the start
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the outside reader found the requirement well written. It says nothing about the code.

## Requirement Completeness

- [x] CHK001 Is the outcome defined for every pair of old value (usable, not usable) and answer of the store? [Completeness, Spec §FR-001, §FR-002, §FR-005, Data model]
- [x] CHK002 Is it specified where, and for how long, the person is told that a key is still in the file? [Completeness, Spec §FR-003, US2]

## Requirement Clarity

- [x] CHK003 Is "usable" defined? [Clarity, Spec §FR-002]
- [x] CHK004 Is "nothing is stored" distinguished from "can't say" and from "can't be read out"? [Clarity, Spec §FR-001, §FR-002]
- [x] CHK005 Does the message name the state, the reason and the next step? [Clarity, Spec §Owner texts]

## Requirement Consistency

- [x] CHK006 Is the change to MG-172's rule (a key is always erased from the file) named and limited? [Consistency, Spec §Clarifications, Plan §Constitution Check]
- [x] CHK007 Do the spec and the table of the data model agree in every row? [Consistency, Data model]

## Acceptance Criteria Quality

- [x] CHK008 Can SC-001 to SC-004 be counted? [Measurability, Spec §SC-001..SC-004]

## Scenario and Edge Case Coverage

- [x] CHK009 Is the recovery defined, once the store works again? [Recovery, Spec §US1, §US2]
- [x] CHK010 Are several keys in one file addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK011 Is a store that never works addressed, with a way out for the person? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is the case addressed in which the store reports a failure but took the key? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK013 Is it required that no part of a key is shown, with a way to measure it? [Security, Spec §FR-004, SC-004]
- [x] CHK014 Is the risk of leaving a key as plain text named and weighed? [Security, Spec §Clarifications, §Assumptions]

## Dependencies & Assumptions

- [x] CHK015 Are the features named that this one builds on? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads this state; it does not change it.
- Ticked on 2026-12-28 from the outside reader's report MidiGenesis-tmp/closeout/converge-4962-g13.md, part (f), read at 59f7266c53. CHK002, CHK005 and CHK007 were met too, but their text changed afterwards (the third notice, the report's new value); they wait for another reading.
- The same report's section "Second reading", read at f9f01ec1e0, calls CHK002 and CHK007 met and CHK005 not met. Since then the third notice names its reason, the edge cases say when the notice ends, and the data model has one more value, so all three wait for another reading.
- CHK002, CHK005 and CHK007 ticked on 2026-12-28 from the same report, section "Third reading", read at 2064f53f22.
