# Checklist: money and the person's choice (MG-4666)

**Purpose**: review of the requirements before the build: nothing is sent, freed or decided without the person
**Created**: 2026-12-27
**Feature**: [spec.md](../spec.md)

**Note**: These boxes belong to the reviewer. A ticked box means that the requirement is written well enough, not that code exists. Ticks only from a written report, named in the commit.

## Completeness

- [ ] CHK001 Is it defined which requests are listed, also those whose record was closed? [Completeness, Spec §FR-001, data-model]
- [ ] CHK002 Are the choices given for every state of a request, with a reason where one isn't available? [Completeness, data-model, contracts]
- [x] CHK003 Is every text defined that the person sees before a decision? [Completeness, contracts/choice.md]
- [x] CHK004 Is it defined what the panel says when a request ends with no known outcome? [Completeness, Spec §FR-010]

## Clarity

- [x] CHK005 Is "decided" defined for both choices, with the moment from which it counts? [Clarity, Clarifications]
- [x] CHK006 Is it unambiguous that neither choice frees, settles or books an amount? [Clarity, Spec §FR-004, §FR-005]
- [x] CHK007 Is it plain to a person that a new request costs on top of the earlier one? [Clarity, contracts/choice.md]
- [x] CHK008 Is it stated that the studio doesn't keep the words of a request, and what the person does then? [Clarity, Spec §FR-013]

## Consistency

- [x] CHK009 Do the rules agree with the rulings in the ledger notes (amount, status count, receipt)? [Consistency, Clarifications]
- [x] CHK010 Are the changes to MG-4716 named (button, mark "sent again by you", settlement note)? [Consistency, Clarifications, plan §Design]
- [x] CHK011 Does the rule for Enter and Esc hold for each box? [Consistency, Spec §FR-009, contracts]

## Scenario coverage

- [x] CHK012 Is a stop defined before and after each write, for both choices? [Coverage, Recovery, Spec §User paths, plan §Order of the writes]
- [ ] CHK013 Are two windows and a request that is still running covered? [Coverage, Spec §Edge Cases, §FR-011]
- [x] CHK014 Is the case covered in which both amounts don't fit the limit? [Coverage, Spec §FR-008]
- [ ] CHK015 Are damaged, unreadable and newer records covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 Are songs covered that are read-only, or that were never stored? [Edge Case, Spec §Edge Cases]

## Measurability

- [ ] CHK017 Does each requirement on money have a test and a planted fault that turns it red? [Measurability, Spec §Tests and planted faults]
- [x] CHK018 Can "sent at most once per old request" be counted? [Measurability, Spec §FR-007, §SC-003]

## Dependencies and scope

- [x] CHK019 Is the order with MG-4803 stated, with its reason? [Dependency, plan §Order with other work]
- [x] CHK020 Does every part of the ledger entry have a place, here or elsewhere? [Scope, Spec §Out of scope]

## Notes

- 2026-12-28: CHK003-CHK012, CHK014, CHK018, CHK019 and CHK020 ticked by hand from the outside reading
  C:/GIT/MidiGenesis-tmp/closeout/converge-4803-g14.md §5 ("met"); the text each cites is unchanged since 9336aaa938 (CHK020's
  stale tasks.md line was corrected in 460efd53ed). Left open although called met there, because what they cite changed after it
  (ruling 498 row in data-model.md, ruling 495 in the Edge Cases): CHK001, CHK002, CHK013, CHK015, CHK016, CHK017.
