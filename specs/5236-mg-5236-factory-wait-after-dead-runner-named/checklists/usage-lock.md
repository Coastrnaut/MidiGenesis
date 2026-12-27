# Usage lock Checklist: A dead runner's empty lock file blocks no usage reading

**Purpose**: Are the requirements for taking over and for not taking over a lock written clearly and completely?
**Created**: 2026-12-27
**Feature**: [spec.md](../spec.md)

**Ownership**: the outside reader ticks. `[x]` means that the requirement is written well, not that the code is done.

## Requirement Completeness

- [x] CHK001 Are the states of a lock file all named (no file, living owner, dead owner, no owner and held, no owner and young, old, or with a time ahead)? [Completeness, Spec §FR-001..FR-005]
- [x] CHK002 Is it said for which locks and at how many places the rule holds? [Completeness, Spec §FR-006]
- [x] CHK003 Is it said what stays as it is? [Completeness, Spec §FR-005, FR-007, FR-010]
- [x] CHK004 Is what is left out named, with the reason? [Completeness, Spec "Out of scope"]

## Requirement Clarity

- [x] CHK005 Is "without an owner" clear enough to be tested, also for a file with unreadable content? [Clarity, Spec §FR-001]
- [x] CHK006 Are 10 seconds, 5 seconds of watching and 5 seconds until the line kept apart clearly? [Clarity, Spec §FR-001, FR-004, FR-009]
- [x] CHK007 Is it clear that the operating system decides about a living holder, not the age of the file? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK008 Do story 1 (go on) and story 2 (never two at once) fit together in every state? [Consistency, Spec US1, US2]
- [x] CHK009 Do FR-008 and story 2 scenario 3 say the same about Linux and macOS? [Consistency]
- [x] CHK010 Is the choice for Linux and macOS backed by what research.md says about the protection there? [Consistency, research R3]

## Scenario and Edge Case Coverage

- [x] CHK011 Is the slow living program covered, also when it is a program from before this change? [Coverage, Spec US2, FR-007]
- [x] CHK012 Are a clock set back and a clock set forward covered, with an end in both cases? [Edge Case, Spec "Edge Cases"]
- [x] CHK013 Is it said what happens when two waiting programs find the same leftover file? [Edge Case]
- [x] CHK014 Is it said how Stop, Offline and Ctrl+C act during the wait? [Coverage, Spec "Edge Cases"]

## Acceptance Criteria Quality

- [x] CHK015 Can every success criterion be measured with the stand-in alone? [Measurability, Spec §SC-001..SC-004]
- [x] CHK016 Is it said when the waiting line appears, how often, and when it does not? [Measurability, Spec §FR-009]

## Dependencies & Assumptions

- [x] CHK017 Are the figures that nobody has ruled on marked as assumptions? [Assumption]
- [x] CHK018 Is the wording marked as not approved? [Assumption, contracts/waiting-line.md]

## Notes

- `/speckit-implement` reads the boxes and does not change them.
- Ticked from the written report of the outside reader (agent a8ad4ef11ed37e859, `C:/GIT/MidiGenesis-tmp/slot4-next/reader-5236.txt`): CHK005 and CHK017 in the second reading at 863b348d83, all others in the first at 72a4ddf2a5.
