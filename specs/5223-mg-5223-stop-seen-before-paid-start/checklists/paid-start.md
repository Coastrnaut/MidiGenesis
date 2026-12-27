# Paid Start Checklist: MG-5223, the stop is seen before a paid start

**Purpose**: Are the requirements about when a paid song may start complete, clear and testable?
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Review Ownership**: for the outside reader, before the code is written. `[x]` means the reader found the requirement well written; it says nothing about the
code. The boxes are ticked from the reader's report, and that report is named in the notes.

## Completeness

- [x] CHK001 Does the table "Stops" name every stop that the runner can set before or after a song at b520fe3526? [Completeness, Spec §Stops]
- [x] CHK002 Is it said for each stop whether it comes from another song, a person, another runner or the machine? [Completeness, Spec §Stops]
- [x] CHK003 Is it defined what stays allowed when a stop comes after a song was booked? [Completeness, Spec §FR-004]
- [x] CHK004 Is it defined what a job does after it had to wait? [Completeness, Spec §FR-003]
- [x] CHK005 Are routes without a usage reading covered? [Coverage, Spec §FR-009]

## Clarity

- [x] CHK006 Are "look", "booked" and "being closed" defined so that two readers place the same moment? [Clarity, Spec §Key Entities]
- [x] CHK007 Is "the last point before the song is booked" clear enough to say whether an order of steps is right or wrong? [Clarity, Spec §FR-001]
- [x] CHK008 Is the length of the wait bounded by something named? [Clarity, Spec §Clarifications]

## Consistency

- [x] CHK009 Do FR-001 and FR-004 agree for a stop that comes in the moment of booking? [Consistency, Spec §Edge Cases]
- [x] CHK010 Does FR-005 agree with MG-4562, MG-3930 and docs/cli/README.md on which stop outranks which? [Consistency, Spec §FR-005]
- [x] CHK011 Are the wait for a limit's reset (MG-3910) and the wait of this feature kept apart? [Consistency, Spec §US3]

## Testability

- [x] CHK012 Has every requirement a test and, where it guards money, a planted fault? [Measurability, Spec §Tests and planted faults]
- [x] CHK013 Is each test described so that it is red every time without the repair, with no time as a condition? [Measurability, Plan §Tests]
- [x] CHK014 Does each planted fault A to G name a test that must turn red, and can it? [Measurability, Plan §Planted faults]
- [x] CHK015 Can SC-001 to SC-005 be decided from a test log alone? [Measurability, Spec §Success Criteria]

## Edge cases

- [x] CHK016 Are two replies at once, three jobs, the last song and a hanging reading addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK017 Is it required that no job can wait for ever or for itself, also when a record cannot be written? [Edge Case, Spec §FR-006]
- [x] CHK018 Is a kill during the reading or the wait covered, with nothing sent twice? [Recovery, Spec §User paths, §FR-008]
- [x] CHK019 Is it stated which one new line the person sees, and that no other text, code or file is new? [Coverage, Spec §FR-005]

## Notes

- First outside reading: judge-5223.md (26 Dec 2026, at d42f41ed26): CHK001, 006, 008, 012, 013 not met; its five points were worked in at 9c9ee030fd.
- Ticks: from the same reader's "Second look, at 9c9ee030fd", box by box. CHK015 was met there only with the changed sentence of SC-001; that change is b8d0778282.
- CHK013: no exception. The case of the dropped usage hold is red without the repair too (reading 2 finds the hold and song 2 is refused); with the repair it guards fault F.
