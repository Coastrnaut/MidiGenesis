# Paid Answers Checklist: A later answer that can't be stored doesn't hide the earlier ones (MG-4400)

**Purpose**: test whether the requirements about paid answers and honest messages are complete and clear
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer other than the author found the requirement well written. It says nothing about the code.

## Requirement Completeness

- [ ] CHK001 Is it stated for every kept answer when and where it is listed? [Completeness, Spec §FR-001, FR-004]
- [ ] CHK002 Is it stated what happens to the one answer that couldn't be stored, and that the person is told? [Completeness, Spec §FR-002, Assumptions]
- [ ] CHK003 Is it stated that neither the action nor the later hand-over sends anything? [Completeness, Spec §FR-005]
- [ ] CHK004 Is the content of the action's record defined for this case? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK005 Are "stored", "listed" and "hand-over" defined and used with one meaning? [Clarity, Spec §Key Entities]
- [ ] CHK006 Is it clear when the window may say "Not created"? [Clarity, Spec §FR-006, SC-002]
- [ ] CHK007 Is it clear what "Open approvals" does while answers are not listed yet, and when the song is still locked? [Clarity, Spec §US2, FR-004]

## Requirement Consistency

- [ ] CHK008 Do the rules agree with MG-4048 (store before the next request), MG-4131 (refused answers kept) and MG-1456 (recovered answers)? [Consistency, Spec §Assumptions]
- [ ] CHK009 Does the rule that answers are listed only when the action ends agree with "at once"? [Consistency, Spec §Clarifications, FR-001]

## Acceptance Criteria Quality

- [ ] CHK010 Can every success criterion be counted? [Measurability, Spec §SC-001 to SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are the first-answer failure, only refused answers, equal answers and a stop of the program covered? [Coverage, Spec §Edge Cases]
- [ ] CHK012 Is it stated what happens when the window of the action is closed before the answers are listed? [Coverage, Spec §Edge Cases]

## Dependencies and Public Text

- [ ] CHK013 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-009]

## Notes

- `/speckit-implement` reads these boxes and never changes them.
