# Money and Credentials Checklist: No program silently undoes another's change to the key ring

**Purpose**: Judge whether the written requirements protect caps, spend and credentials when several programs change the key ring
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: this checklist belongs to the reviewer. `[x]` means that the reviewer found the requirement well written. It does not
mean that the work is done. The building agent does not tick items.

## Requirement Completeness

- [x] CHK001 - Are all programs and actions that write the key-ring record named, including the paid session and the tool that opens it? [Completeness, Spec §FR-001]
- [x] CHK002 - Is it specified what a paid session decides on the fresh record and what it may keep in memory? [Completeness, Spec §FR-004]
- [x] CHK003 - Are requirements defined for every point where the record and the credential can come apart (add, import, removal)? [Completeness, Spec §FR-006]
- [x] CHK004 - Is it documented which other money records are out of scope? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [x] CHK005 - Is "the change no longer applies" explained with the cases it covers? [Clarity, Spec §FR-005]
- [x] CHK006 - Is the lock's waiting time given as a number, with the code and exit code of the refusal? [Clarity, Spec §FR-008]
- [x] CHK007 - Is it clear when a reservation may go down and when it may not? [Clarity, Spec §FR-003]
- [x] CHK008 - Is it clear during which moments the lock must not be held? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK009 - Do the removal order in the Clarifications, the edge case of a program that dies and FR-006 agree? [Consistency, Spec §Clarifications, §FR-006]
- [x] CHK010 - Do the owner texts match the refusals that FR-005 to FR-008 require, with none missing? [Consistency, Spec §Owner texts]
- [x] CHK011 - Does the contract's table of codes agree with the spec on what is unchanged and what is taken back? [Consistency, Spec §FR-006, §FR-007]

## Acceptance Criteria Quality

- [x] CHK012 - Can "0 lost changes" be measured from the stated number of programs and changes? [Measurability, Spec §SC-001]
- [x] CHK013 - Does the success criterion for each writer say that the test must fail with the old way of saving? [Measurability, Spec §SC-002]
- [x] CHK014 - Can the pairing of credentials and live labels be judged objectively after a refusal? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are scenarios written for another program's added key, lowered cap, changed terms and removal during the wait? [Coverage, Spec §US1]
- [x] CHK016 - Are two sessions that both book cost on one key covered? [Coverage, Spec §US2]
- [x] CHK017 - Is it specified what happens when the roll-back itself fails? [Coverage, Spec §US3, §FR-006]
- [x] CHK018 - Is it specified what happens when a cost cannot be booked because the lock is busy? [Coverage, Spec §Clarifications]
- [x] CHK019 - Are a killed lock holder, a damaged record and a record replaced without confirmation all covered? [Edge Case, Spec §US3, §Edge Cases]
- [x] CHK020 - Is the panel's view specified after refused actions as well as after successful ones? [Coverage, Spec §FR-009]

## Dependencies and Assumptions

- [x] CHK021 - Is the limit stated that an older program does not take the lock? [Assumption, Spec §Assumptions]
- [x] CHK022 - Is it required that neither messages nor the lock's name hold key text, and that tests keep away from the real store? [Security, Spec §FR-010, §Assumptions]

## Notes

- `/speckit-implement` reads the state of this checklist but does not change its marks.
- 17 items ticked on the verdict of the outside reader (MidiGenesis-tmp/judge-files/4756.md, read at 3e8525588d); CHK002, 003, 010, 011 and 019 wait for a second reading.
- CHK002, 003 and 019 ticked on 2026-12-28 from the second reading, MidiGenesis-tmp/closeout/converge-4962-g13.md, part (f), read at 59f7266c53. CHK011 was met too, but the contract's table of codes changed afterwards. CHK010 is not met yet.
- CHK001 and CHK018 are open again since 2026-12-28: FR-001 and the answer about a busy lock changed after their reading.
- CHK011 and CHK018 ticked on 2026-12-28 from the same report, section "Second reading", part (b), read at f9f01ec1e0. CHK001 was met too, but FR-001 changed afterwards. CHK010 was not met; owner text 1 names the paid run since then. Both wait for another reading.
- CHK001 and CHK010 ticked on 2026-12-28 from the same report, section "Third reading", read at 2064f53f22.
