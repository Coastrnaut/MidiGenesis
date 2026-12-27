# Closing Checklist: "Save & close" in Run controls really closes (MG-4405)

**Purpose**: test whether the requirements about closing and recovery are complete and clear
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer other than the author found the requirement well written. It says nothing about the code.

## Requirement Completeness

- [x] CHK001 Is it stated what the button does in which order (pause, record, close)? [Completeness, Spec §FR-001, FR-003] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-001 to FR-003, US1-1
- [x] CHK002 Is it stated what remains when the window stays open: the run's state, the message and the newest record? [Completeness, Spec §FR-005, US2] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-005, clarification spec.md:26-27, US2-1
- [x] CHK003 Is it stated what happens to typed text that isn't part of a version? [Completeness, Spec §FR-004] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-004, US2-2, SC-003
- [x] CHK004 Is it stated that the button sends nothing? [Completeness, Spec §FR-007] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-007

## Requirement Clarity

- [x] CHK005 Is "record of a normal close" defined, and who writes it? [Clarity, Spec §Key Entities, FR-002] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): Key Entities and FR-002 (only the closing of the window writes it)
- [x] CHK006 Is "the same way as the window's own close" clear enough to judge a difference? [Clarity, Spec §FR-001] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-001: the same questions, saving and record

## Requirement Consistency

- [x] CHK007 Do the rules agree with MG-459, whose text promised a close checkpoint, and is the change recorded there? [Consistency, specs/459 amendment 001] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): specs/459-*/amendments/001.md records the change
- [x] CHK008 Do the rules agree with MG-345 and MG-4350 about what the next start asks? [Consistency, Spec §US1, US2] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): US1-2 and US2-2 give what the next start asks; agrees with MG-4350 FR-009

## Acceptance Criteria Quality

- [x] CHK009 Can every success criterion be counted? [Measurability, Spec §SC-001 to SC-004] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): SC-001 to SC-004 are counts

## Scenario and Edge Case Coverage

- [x] CHK010 Are a run never started, a cancelled run, running tasks, a draft branch and a double press covered? [Coverage, Spec §Edge Cases] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): spec.md:70-78
- [x] CHK011 Is it stated what happens to songs that already hold a false close record? [Coverage, Spec §Assumptions] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): Assumptions: they stay, the next real close writes a new one
- [x] CHK012 Is the failure of pausing or recording told apart from a window that stays open? [Coverage, Spec §FR-005, FR-006] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-005 against FR-006, edge spec.md:75

## Dependencies and Public Text

- [x] CHK013 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-008] -> right, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): FR-008, Assumptions; docs/guides/ai-composer.md:200, :359, :504 say it

## Notes

- `/speckit-implement` reads these boxes and never changes them.
