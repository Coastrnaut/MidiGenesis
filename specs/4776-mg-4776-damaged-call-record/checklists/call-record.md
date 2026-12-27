# Call Record Requirements Checklist: damaged lines in the record of paid requests

**Purpose**: Check that the requirements for damaged lines, the notice, refused resends, numbers and locks are complete, clear and testable
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: Reviewer-owned. `[x]` means that the reviewer found the requirement's quality sufficient, not that the work is done.

## Requirement Completeness

- [x] CHK001 Is it defined which lines count as damaged, including lines that can be read but are no record? [Completeness, Spec §FR-001, §Edge Cases]
- [x] CHK002 Are the content of the notice and the content of the status line both specified for damaged lines? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK003 Is every state of the record in which a resend must be refused listed? [Completeness, Spec §FR-004]
- [x] CHK004 Is it specified what happens to an amount already reserved when a resend is refused late? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 Is "could be about the same call" replaced by a rule that can be decided from the record alone? [Clarity, Spec §FR-004, §Clarifications]
- [x] CHK006 Is the wording "may be missing", without a number, exact about what the studio knows and doesn't know? [Clarity, Spec §User Story 1, §Edge Cases]
- [x] CHK007 Is the number of lines named in a long list stated? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK008 Do the notice requirements agree with those of MG-4716, with one notice only and one sentence replaced? [Consistency, Spec §FR-002, §Assumptions]
- [x] CHK009 Do "a damaged line never stops a new send" and "check your account before you send anything again" fit together without a hidden block? [Consistency, Spec §FR-012, §FR-002]
- [x] CHK010 Are the requirements on request numbers and on the lock consistent with "nothing is held while a request is at the provider"? [Consistency, Spec §FR-008, §FR-009]

## Acceptance Criteria Quality

- [x] CHK011 Can each success criterion be measured, with "every possible cut" and "0 bytes" as fixed numbers? [Measurability, Spec §SC-001, §SC-004]
- [x] CHK012 Does each requirement have an acceptance scenario, an edge case or a success criterion that decides it? [Acceptance Criteria, Spec §Requirements]

## Scenario and Edge Case Coverage

- [x] CHK013 Are open, closing and resend lines each covered as the damaged one? [Coverage, Spec §Overview, §Edge Cases]
- [x] CHK014 Are two windows at the same time covered for the resend key and for the request number? [Coverage, Spec §User Story 2, §Edge Cases]
- [x] CHK015 Is a whole last line without its line end told apart from a cut-off one? [Edge Case, Spec §Edge Cases]
- [x] CHK016 Is it stated that the notice comes back at each opening and that no way to settle it is included? [Gap, Spec §Clarifications]

## Privacy, Dependencies & Assumptions

- [x] CHK017 Is it stated what the messages must not show? [Security, Spec §FR-011]
- [x] CHK018 Are the dependencies on MG-4716 and MG-4774, and the limit with an older version of the studio, stated? [Dependency, Spec §Assumptions]
- [x] CHK019 Is the claim that no product door resends today dated and backed by a check? [Assumption, Spec §FR-010, §Assumptions]

## Notes

- Items stay open for the outside judge. `/speckit-implement` reads this state and doesn't change it.

- 2026-12-26, after the independent reader's judge-4716-4776.md (Part 2, read at ff11062f66): ticked by hand, one at a
  time, only items the reader lists as CONFIRMED whose spec text and code the repairs did not touch: CHK001, 002, 006, 007,
  009, 010, 011, 013, 015, 016, 018 and 019 (source: judge-4716-4776.md, sha ff11062f66). Open for the second reading:
  CHK003, 008 and 012 (not confirmed, repaired since), and CHK004, 005, 014 and 017, whose FR-004, User Story 2 or messages
  (the resend now also reads the cost record, with two new refusals) changed.
- 2026-12-26 (second independent reading, C:/GIT/MidiGenesis-tmp/judge-4716-4776-second.md, read at 2c98f515d8): ticked by hand, one box at a time, only the items it calls MET: CHK004, 005, 008, 014 and 017 (5 boxes). Open for the next reader: CHK003 and CHK012, repaired in fe7f7b3517 (FR-004 names the missing record; US4 scenarios 7, 8 and two edge cases).
- 2026-12-26 (addendum of the second reading, C:/GIT/MidiGenesis-tmp/judge-4716-4776-second.md, read at ccf83bb159): ticked by hand, one box at a time: CHK003 (MET). CHK012 stays open: the addendum found AC8 false (E3); repaired in 7245701598 and 9be18062e3, for the next reader.
- 2026-12-26 (last look of the second reading, reader a23c8, C:/GIT/MidiGenesis-tmp/judge-4716-4776-second.md "Last look", read at e6d111dc9c): ticked by hand: CHK012 (MET).
