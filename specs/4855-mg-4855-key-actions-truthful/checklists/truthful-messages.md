# Truthful Messages Checklist: Key actions tell the truth when saving or reading fails

**Purpose**: Unit tests of the requirements for what a person is told about a key
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the outside reader found the requirement well written. It says nothing about the code.

## Requirement Completeness

- [ ] CHK001 Is it specified for each thing that connecting changes (key, permission, settings) what the message says when it can't be put back? [Completeness, Spec §FR-003, Contract]
- [x] CHK002 Are requirements defined for a store that can't be read before anything is stored, and for a stored value that can't be read? [Completeness, Spec §FR-001]
- [x] CHK003 Are all places named where the key's state is shown? [Completeness, Spec §FR-005]
- [ ] CHK004 Is a permission that can't be saved covered apart from one that can't be withdrawn? [Completeness, Spec §FR-002, US1]

## Requirement Clarity

- [ ] CHK005 Is the condition for "Nothing was changed" unambiguous? [Clarity, Spec §FR-003, US1]
- [ ] CHK006 Does each new text tell the person what to do next? [Clarity, Contract]
- [x] CHK007 Is "can't be read" distinguished from "nothing is stored" in words that a person understands? [Clarity, Spec §FR-004, Contract]
- [ ] CHK008 Is it clear when a text says "may still be stored" and not "is stored"? [Clarity, Contract]

## Requirement Consistency

- [x] CHK009 Do FR-001 and the lead's ruling (never delete a key because the store couldn't be read) agree in every row of the data model? [Consistency, Spec §FR-001, Data model]
- [ ] CHK010 Do the texts agree with those of MG-4683 and MG-4823 for the same situations? [Consistency, Spec §What this feature does not do]

## Acceptance Criteria Quality

- [x] CHK011 Can SC-001 to SC-005 be counted? [Measurability, Spec §SC-001..SC-005]

## Scenario and Edge Case Coverage

- [x] CHK012 Is the case defined in which several things can't be put back? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 Is the case defined in which a store reports a failure although it did the work? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Is it stated what stays the same on a computer without a supported store? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK015 Is it required that no message holds any part of a key, with a way to measure it? [Security, Spec §FR-006, SC-004]

## Dependencies & Assumptions

- [ ] CHK016 Is it stated which related key actions are left out, and where they are covered? [Scope, Spec §What this feature does not do]

## Notes

- `/speckit-implement` reads this state; it does not change it.
- Ticked on 2026-12-28 from the outside reader's report MidiGenesis-tmp/closeout/converge-4962-g13.md, part (f), read at 59f7266c53. CHK001, CHK004 and CHK013 were met too, but their text changed afterwards (ruling 490). CHK005, 006, 008, 010 and 016 were not met.
