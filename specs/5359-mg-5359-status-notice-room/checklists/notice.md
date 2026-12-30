# Notice Room Checklist: The status bar keeps room for a short notice

**Purpose**: Check whether the requirements about the notice's room, stepping aside, coming back and accessibility are well written
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Note**: This list belongs to the reviewer. `[x]` means that the reviewer found the requirement well written, not that the work is done.

## Room

- [ ] CHK001 Is the room a notice may take given as a measurable amount? [Clarity, Spec §FR-001]
- [ ] CHK002 Is it defined what "short" means, and what happens to a longer notice? [Clarity, Spec §Assumptions, Edge Cases]
- [ ] CHK003 Are the text sizes, the window width and the sentence for the measurement named? [Measurability, Spec §SC-001]

## Stepping aside

- [ ] CHK004 Is the order of the fields complete, and is it said which fields never step aside? [Completeness, Spec §FR-003, US2 scenario 5]
- [ ] CHK005 Is the exception for the low-space warning stated wherever the order is? [Consistency, Spec §FR-003, Clarifications]
- [ ] CHK006 Does the rule agree with MG-535 FR-005 about the save status? [Consistency, Spec §FR-008]
- [ ] CHK007 Is it defined what happens when stepping aside is not enough? [Coverage, Spec §Edge Cases]

## Coming back

- [ ] CHK008 Is every way back (end of the notice, ten seconds, focus) stated and measurable? [Completeness, Spec §FR-004, SC-002]
- [ ] CHK009 Is it clear that the short words stay as long as the notice while the fields aside do not? [Ambiguity, Spec §FR-004]
- [ ] CHK010 Is a new notice during the ten seconds covered? [Coverage, Spec §Edge Cases]

## Accessibility and stability

- [ ] CHK011 Are keyboard and screen reader requirements for a field aside defined? [Coverage, Spec §FR-005]
- [ ] CHK012 Is the behaviour without a notice stated as "unchanged"? [Completeness, Spec §FR-006]
- [ ] CHK013 Is "settles" given as a number? [Clarity, Spec §FR-007]

## Notes

- The boxes stay open until an outside reader's report (tick rule).
