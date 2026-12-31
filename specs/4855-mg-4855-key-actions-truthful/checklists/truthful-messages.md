# Truthful Messages Checklist: Key actions tell the truth when saving or reading fails

**Purpose**: Unit tests of the requirements for what a person is told about a key
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the outside reader found the requirement well written. It says nothing about the code.

## Requirement Completeness

- [x] CHK001 Is it specified for each thing that connecting changes (key, permission, settings) what the message says when it can't be put back? [Completeness, Spec §FR-003, Contract]
- [x] CHK002 Are requirements defined for a store that can't be read before anything is stored, and for a stored value that can't be read? [Completeness, Spec §FR-001]
- [x] CHK003 Are all places named where the key's state is shown? [Completeness, Spec §FR-005]
- [x] CHK004 Is a permission that can't be saved covered apart from one that can't be withdrawn? [Completeness, Spec §FR-002, US1]

## Requirement Clarity

- [x] CHK005 Is the condition for "Nothing was changed" unambiguous? [Clarity, Spec §FR-003, US1]
- [x] CHK006 Does each new text tell the person what to do next? [Clarity, Contract]
- [x] CHK007 Is "can't be read" distinguished from "nothing is stored" in words that a person understands? [Clarity, Spec §FR-004, Contract]
- [x] CHK008 Is it clear when a text says "may still be stored" and not "is stored"? [Clarity, Contract]

## Requirement Consistency

- [x] CHK009 Do FR-001 and the lead's ruling (never delete a key because the store couldn't be read) agree in every row of the data model? [Consistency, Spec §FR-001, Data model]
- [x] CHK010 Do the texts agree with those of MG-4683 and MG-4823 for the same situations? [Consistency, Spec §What this feature does not do]

## Acceptance Criteria Quality

- [x] CHK011 Can SC-001 to SC-005 be counted? [Measurability, Spec §SC-001..SC-005]

## Scenario and Edge Case Coverage

- [x] CHK012 Is the case defined in which several things can't be put back? [Edge Case, Spec §Edge Cases]
- [x] CHK013 Is the case defined in which a store reports a failure although it did the work? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Is it stated what stays the same on a computer without a supported store? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK015 Is it required that no message holds any part of a key, with a way to measure it? [Security, Spec §FR-006, SC-004]

## Dependencies & Assumptions

- [x] CHK016 Is it stated which related key actions are left out, and where they are covered? [Scope, Spec §What this feature does not do]

## Notes

- `/speckit-implement` reads this state; it does not change it.
- Ticked on 2026-12-28 from the outside reader's report MidiGenesis-tmp/closeout/converge-4962-g13.md, part (f), read at 59f7266c53. CHK001, CHK004 and CHK013 were met too, but their text changed afterwards (ruling 490). CHK005, 006, 008, 010 and 016 were not met.
- CHK001, 004, 005, 008, 013 and 016 ticked on 2026-12-28 from the same report, section "Second reading", part (b), read at f9f01ec1e0. CHK006 was not met; three texts got a next step since then. CHK010 was met, but
  those texts changed afterwards, and CHK007 is open again for the same reason. These three wait for another reading.
- The same report's section "Third reading", read at 2064f53f22, calls CHK006, 007 and 010 met. They stay open for one more look, because three texts changed since then: they now give the same next step as MG-4683, as that reading suggested.
- CHK006, 007 and 010 ticked on 2026-12-28 from the same report, section "Fourth reading", part (1), read at 37d3c5c72a. For CHK016 the sentence about old settings got the reader's words "(repaired by MG-4962)" afterwards; the reader says that this is no box.
- CHK001, 005, 006, 007, 010 and 016 are open again since 2026-12-29: FR-004, FR-007, story 1 scenarios 8 and 9, story 3 scenarios 5 to 7, the limits and three rows of the contract
  are new. They wait for an outside reader.
- CHK005 and CHK016 ticked on 2026-12-29 from the outside reader's report MidiGenesis-tmp/closeout/converge-4855-others-key.md, part 2, read at c8ad471a74. The rows and the scenario that it names for CHK005 are
  unchanged; the limit added since then is its own point K1, of which it says that it is no left-out key action.
- That report calls CHK001, 006, 007 and 010 met too, but afterwards the contract's rows got the reader's words, one new row ("the key you just entered is still stored") and "Nothing was removed". They stay
  open for one more look, and CHK008 is open again for the same reason: a text now says "is still stored".
- CHK001, 006, 007, 008 and 010 ticked on 2026-12-29 from the same report, section "Second look", which read 9e474684a0 and calls each of them met. No text changed since then.
