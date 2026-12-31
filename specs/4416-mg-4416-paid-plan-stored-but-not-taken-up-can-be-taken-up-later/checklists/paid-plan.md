# Paid Plan Checklist: A paid plan that is stored can be taken up later

**Purpose**: Check whether the requirements say completely, clearly and without contradiction when a stored plan is used, and that nobody pays twice unknowingly
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that an independent reader found the requirement well written. It does not mean that the work is done. The builder ticks nothing here; `/speckit-implement` reads the boxes and
doesn't change them.

## Requirement Completeness

- [ ] CHK001 Is it specified how a person learns that a plan waits, at the failed command, at the status and at a rerun? [Completeness, Spec §FR-005, §FR-008, §FR-009]
- [ ] CHK002 Is every outcome of an earlier request covered (stored, damaged, refused, failed, unknown)? [Completeness, Spec §FR-003, §FR-004]
- [ ] CHK003 Is it specified what a new request must still pass (consent, budget, other checks)? [Completeness, Spec §FR-006]
- [ ] CHK004 Is it specified what becomes of the first plan when the new request brings none? [Completeness, Spec §FR-007]
- [ ] CHK005 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-012]

## Requirement Clarity

- [ ] CHK006 Are "stored plan", "waiting plan", "taken up" and "damaged" defined so that they can't be mixed up? [Clarity, Spec §Words]
- [ ] CHK007 Is it clear that `--resume` alone sends nothing while a plan waits? [Clarity, Spec §FR-001]
- [ ] CHK008 Is the difference between `--abandon-uncertain` and `--abandon-stored-plan ID` clear to a person who reads only the message? [Clarity, Spec §FR-005]
- [ ] CHK009 Is it clear which plan waits when there are two? [Clarity, Spec §Words, §Edge Cases]

## Requirement Consistency

- [ ] CHK010 Do the requirements agree with MG-4363 on what is shown after a failure, and name the sentence that changes? [Consistency, Spec §FR-008, §Assumptions]
- [ ] CHK011 Does refusing at `--abandon-uncertain` meet the acceptance "says before it sends that a stored plan exists"? [Consistency, Spec §FR-005]
- [ ] CHK012 Do the edge cases for a song with AI notes agree with MG-4378? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK013 Can each success criterion be counted from the outside (commands, requests, booked attempts, songs)? [Measurability, Spec §SC-001 to §SC-004]
- [ ] CHK014 Does every requirement that can break have a check and a planted fault that turns exactly that check red? [Traceability, Spec §Which test shows each requirement as broken]

## Scenario and Edge Case Coverage

- [ ] CHK015 Is a second failure while the plan is taken up covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 Is a plan covered that the person repaired or approved in the studio? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 Is the studio's own flow page covered, and is it said why the first story doesn't exist there? [Coverage, Spec §Background, §FR-010]
- [ ] CHK018 Are flows from before this feature, and older programs, covered? [Coverage, Spec §Edge Cases]

## Safety of Sends and Private Data

- [ ] CHK019 Is it stated that nothing is sent by itself and that sent texts stay the same? [Completeness, Spec §FR-011]
- [ ] CHK020 Is it said why the stored plan isn't checked again with today's list of private names? [Privacy, Spec §Clarifications]

## Dependencies & Assumptions

- [ ] CHK021 Is the order after MG-4363 stated, and what happens to its "Known gap"? [Dependency, Spec §Assumptions]
- [ ] CHK022 Is the new option named as a public contract that the lead has to accept? [Assumption, Spec §Assumptions]
