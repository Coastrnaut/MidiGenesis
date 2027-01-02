# Coverage Checklist: The frozen fixture files are checked in every gate (MG-4935)

**Purpose**: Unit tests for the requirements: is every way a fixture file can change covered, and is the boundary clear?
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the requirement text satisfies the item, not that the code is done.

## Requirement Completeness

- [ ] CHK001 Are changed, missing and added files each covered by a scenario and a requirement? [Completeness, Spec §US1, FR-001, FR-004]
- [ ] CHK002 Is a change to a file together with its row in the list covered? [Coverage, Spec §US1 scenario 5]
- [ ] CHK003 Is it stated which existing rules stay and which are left out? [Completeness, Spec §FR-002, FR-003, Plan §Design]

## Requirement Clarity

- [ ] CHK004 Is the number of compared files given and broken down? [Clarity, Spec §SC-001]
- [ ] CHK005 Is it unambiguous that the sealed set is neither opened, listed nor looked for? [Clarity, Spec §FR-003, Clarifications]
- [ ] CHK006 Is the message for every refused case fixed, with its exit code? [Clarity, Contract]

## Consistency and Measurability

- [ ] CHK007 Do spec, plan and contract name the same option, test and counts? [Consistency]
- [ ] CHK008 Can "nothing of the sealed set is read" be measured? [Measurability, Spec §SC-003]
- [ ] CHK009 Is the time limit a number? [Measurability, Spec §SC-004]

## Edge Cases and Assumptions

- [ ] CHK010 Are Windows line endings and an unreadable list addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK011 Is it stated what happens if the committed files already differ today? [Assumption, Spec §Assumptions]
- [ ] CHK012 Is the unchanged behaviour of the check without the new choice required? [Coverage, Spec §FR-005]

## Notes

- `/speckit-implement` reads the state of these boxes and does not change it.
