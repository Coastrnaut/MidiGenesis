# Name List Requirements Quality Checklist: The person's list of artist and song names is used for every AI plan

**Purpose**: Judge whether the requirements for the list, the refusal, the unreadable list and privacy are complete and clear
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means that a reader who did not write the specification found the requirement good enough. It does not mean that the work is done.

## Requirement Completeness

- [x] CHK001 Is the place of the list named for each way to start the program, with one order? [Completeness, Spec §FR-001, Clarifications] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK002 Is the form of the file (encoding, one name per line, remarks, size) stated? [Completeness, Spec §FR-005, Key Entities] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK003 Is every moment named at which the list must be read? [Completeness, Spec §FR-002, §FR-004] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK004 Is it stated what happens without a list? [Completeness, Spec §FR-009] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Requirement Clarity

- [x] CHK005 Is "cannot be read" broken down into cases that can each be tried? [Clarity, Spec §FR-005] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK006 Is it clear which text of a refusal may hold a name, and why? [Clarity, Spec §Edge Cases] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK007 Is "a letter with an accent next to a match" clear enough to decide a single case? [Clarity, Spec §FR-008] -> wrong on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md); the text is repaired by its builder (a7d59 on fix/small-waiting or a612), then a second look -> right, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): FR-008 names accented Latin (also the accent as its own character), Greek and Cyrillic, and says what happens for punctuation and other scripts; plan_artist_scan_check.cpp:98-107 tries each kind

## Requirement Consistency

- [x] CHK008 Do the window, the repair field and the command follow the same rules for the same list? [Consistency, Spec §FR-002 to §FR-005] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK009 Do the promise of privacy and the number that is shown agree? [Consistency, Spec §FR-006, §FR-007] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK010 Is the difference to the command name in the ledger explained? [Consistency, Assumptions] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Acceptance Criteria Quality

- [x] CHK011 Can each success criterion be counted? [Measurability, Spec §SC-001 to §SC-005] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK012 Does each of AC-1 to AC-4 have a scenario and a planted fault? [Acceptance Criteria, Spec §User Stories] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Scenario and Edge Case Coverage

- [x] CHK013 Are requirements given for the second answer after the repair request? [Coverage, Spec §US1] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK014 Are an empty list, a changed list and a missing named file covered? [Edge Case, Spec §Edge Cases] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK015 Is it stated what an unreadable list stops and what goes on? [Coverage, Spec §US3] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK016 Is every place named in which a listed name must not turn up? [Coverage, Spec §FR-006] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Dependencies & Assumptions

- [x] CHK017 Are the ways to make a plan that stay outside this feature listed? [Assumption, Spec §Assumptions] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Notes

- `/speckit-implement` reads these boxes and does not change them.
