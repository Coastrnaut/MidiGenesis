# Layout Requirements Quality Checklist: Panel into reach, reset one layout only

**Purpose**: Check that reachability and reset-isolation requirements are complete, clear and testable before tasks
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text good enough; it does not mean the code is done.

## Reachability

- [ ] CHK001 - Is "outside every screen" defined precisely enough to decide a partly visible panel? [Clarity, Spec §FR-002, §FR-003, Edge Cases]
- [ ] CHK002 - Is the place an unreachable panel goes to specified? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the feedback the musician gets when a panel was moved specified? [Gap, Spec §FR-002]
- [ ] CHK004 - Are the commands that count as "the command" listed? [Clarity, Spec §FR-001, Assumptions]

## Reset isolation

- [ ] CHK005 - Are the saved values a reset removes listed for both the Edit page and other pages? [Completeness, Spec §FR-004]
- [ ] CHK006 - Is "unchanged" for other layouts measurable? [Measurability, Spec §FR-005, SC-002]
- [ ] CHK007 - Is the other presentation level covered? [Coverage, Spec §Edge Cases]

## Scope

- [ ] CHK008 - Is it stated that no new menu command and no song change are introduced? [Scope, Spec §FR-006]
- [ ] CHK009 - Is it stated whether the corrected placement is saved automatically? [Gap, Spec §Clarifications]
- [ ] CHK010 - Does the acceptance test name match the plan? [Traceability, Spec §SC-003, Plan]
