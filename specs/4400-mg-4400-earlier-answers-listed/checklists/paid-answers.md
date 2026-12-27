# Paid Answers Checklist: A later answer that can't be stored doesn't hide the earlier ones (MG-4400)

**Purpose**: test whether the requirements about paid answers and honest messages are complete and clear
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer other than the author found the requirement well written. It says nothing about the code.

## Requirement Completeness

- [x] CHK001 Is it stated for every kept answer when and where it is listed? [Completeness, Spec §FR-001, FR-004] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-001, FR-004, clarification spec.md:23-25
- [x] CHK002 Is it stated what happens to the one answer that couldn't be stored, and that the person is told? [Completeness, Spec §FR-002, Assumptions] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-002 (had arrived), the edge case spec.md:78-79, Assumptions
- [x] CHK003 Is it stated that neither the action nor the later hand-over sends anything? [Completeness, Spec §FR-005] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-005
- [x] CHK004 Is the content of the action's record defined for this case? [Completeness, Spec §FR-003] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-003, US1-3

## Requirement Clarity

- [x] CHK005 Are "stored", "listed" and "hand-over" defined and used with one meaning? [Clarity, Spec §Key Entities] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): Key Entities define stored answer and hand-over, used that way throughout
- [x] CHK006 Is it clear when the window may say "Not created"? [Clarity, Spec §FR-006, SC-002] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:75 (first answer fails) and SC-002 (never when one was stored)
- [x] CHK007 Is it clear what "Open approvals" does while answers are not listed yet, and when the song is still locked? [Clarity, Spec §US2, FR-004] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-004, US2-2, US2-3, edge :73-74

## Requirement Consistency

- [x] CHK008 Do the rules agree with MG-4048 (store before the next request), MG-4131 (refused answers kept) and MG-1456 (recovered answers)? [Consistency, Spec §Assumptions] -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): MG-4048 FR-004 and its edge case still said the opposite (listed only after reopening); the lead rules 4400 right: amendment 001 in specs/4048-*, named in the Assumptions here; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): specs/4048-*/amendments/001.md names FR-004 and the edge case (4048 spec.md:95) that MG-4400 replaces and what stays; the assumption at spec.md:128 points there. No contradiction with MG-4131 (:76-77) or MG-1456 (:81, :83).
- [x] CHK009 Does the rule that answers are listed only when the action ends agree with "at once"? [Consistency, Spec §Clarifications, FR-001] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:23-25 and FR-001 "when the action ends"

## Acceptance Criteria Quality

- [x] CHK010 Can every success criterion be counted? [Measurability, Spec §SC-001 to SC-004] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): SC-001 to SC-004 are counts

## Scenario and Edge Case Coverage

- [x] CHK011 Are the first-answer failure, only refused answers, equal answers and a stop of the program covered? [Coverage, Spec §Edge Cases] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:75-81
- [x] CHK012 Is it stated what happens when the window of the action is closed before the answers are listed? [Coverage, Spec §Edge Cases] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:83

## Dependencies and Public Text

- [x] CHK013 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-009] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-009; docs/guides/ai-composer.md:188-191 says it

## Notes

- `/speckit-implement` reads these boxes and never changes them.
