# Usage lock Checklist: A dead runner's empty lock file blocks no usage reading

**Purpose**: Are the requirements for taking over and for not taking over a lock written clearly and completely?
**Created**: 2026-12-27
**Feature**: [spec.md](../spec.md)

**Ownership**: the outside reader ticks. `[x]` means that the requirement is written well, not that the code is done.

## Requirement Completeness

- [ ] CHK001 Are the states of a lock file all named (no file, living owner, dead owner, no owner and held, no owner and young, old, or with a time ahead)? [Completeness, Spec §FR-001..FR-005]
- [ ] CHK002 Is it said for which locks and at how many places the rule holds? [Completeness, Spec §FR-006]
- [ ] CHK003 Is it said what stays as it is? [Completeness, Spec §FR-005, FR-007, FR-010]
- [ ] CHK004 Is what is left out named, with the reason? [Completeness, Spec "Out of scope"]

## Requirement Clarity

- [ ] CHK005 Is "without an owner" clear enough to be tested, also for a file with unreadable content? [Clarity, Spec §FR-001]
- [ ] CHK006 Are 10 seconds, 5 seconds of watching and 5 seconds until the line kept apart clearly? [Clarity, Spec §FR-001, FR-004, FR-009]
- [ ] CHK007 Is it clear that the operating system decides about a living holder, not the age of the file? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK008 Do story 1 (go on) and story 2 (never two at once) fit together in every state? [Consistency, Spec US1, US2]
- [ ] CHK009 Do FR-008 and story 2 scenario 3 say the same about Linux and macOS? [Consistency]
- [ ] CHK010 Is the choice for Linux and macOS backed by what research.md says about the protection there? [Consistency, research R3]

## Scenario and Edge Case Coverage

- [ ] CHK011 Is the slow living program covered, also when it is a program from before this change? [Coverage, Spec US2, FR-007]
- [ ] CHK012 Are a clock set back and a clock set forward covered, with an end in both cases? [Edge Case, Spec "Edge Cases"]
- [ ] CHK013 Is it said what happens when two waiting programs find the same leftover file? [Edge Case]
- [ ] CHK014 Is it said how Stop, Offline and Ctrl+C act during the wait? [Coverage, Spec "Edge Cases"]

## Acceptance Criteria Quality

- [ ] CHK015 Can every success criterion be measured with the stand-in alone? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK016 Is it said when the waiting line appears, how often, and when it does not? [Measurability, Spec §FR-009]

## Dependencies & Assumptions

- [ ] CHK017 Are the figures that nobody has ruled on marked as assumptions? [Assumption]
- [ ] CHK018 Is the wording marked as not approved? [Assumption, contracts/waiting-line.md]

## Notes

- `/speckit-implement` reads the boxes and does not change them.
