# Closing Checklist: "Save & close" in Run controls really closes (MG-4405)

**Purpose**: test whether the requirements about closing and recovery are complete and clear
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer other than the author found the requirement well written. It says nothing about the code.

## Requirement Completeness

- [ ] CHK001 Is it stated what the button does in which order (pause, record, close)? [Completeness, Spec §FR-001, FR-003]
- [ ] CHK002 Is it stated what remains when the window stays open: the run's state, the message and the newest record? [Completeness, Spec §FR-005, US2]
- [ ] CHK003 Is it stated what happens to typed text that isn't part of a version? [Completeness, Spec §FR-004]
- [ ] CHK004 Is it stated that the button sends nothing? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK005 Is "record of a normal close" defined, and who writes it? [Clarity, Spec §Key Entities, FR-002]
- [ ] CHK006 Is "the same way as the window's own close" clear enough to judge a difference? [Clarity, Spec §FR-001]

## Requirement Consistency

- [ ] CHK007 Do the rules agree with MG-459, whose text promised a close checkpoint, and is the change recorded there? [Consistency, specs/459 amendment 001]
- [ ] CHK008 Do the rules agree with MG-345 and MG-4350 about what the next start asks? [Consistency, Spec §US1, US2]

## Acceptance Criteria Quality

- [ ] CHK009 Can every success criterion be counted? [Measurability, Spec §SC-001 to SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK010 Are a run never started, a cancelled run, running tasks, a draft branch and a double press covered? [Coverage, Spec §Edge Cases]
- [ ] CHK011 Is it stated what happens to songs that already hold a false close record? [Coverage, Spec §Assumptions]
- [ ] CHK012 Is the failure of pausing or recording told apart from a window that stays open? [Coverage, Spec §FR-005, FR-006]

## Dependencies and Public Text

- [ ] CHK013 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-008]

## Notes

- `/speckit-implement` reads these boxes and never changes them.
