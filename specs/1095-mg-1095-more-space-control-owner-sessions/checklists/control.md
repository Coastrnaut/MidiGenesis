# Control and Sessions Requirements Quality Checklist: More space control and owner task sessions

**Purpose**: Test the written requirements for the control's behavior and safety, its approval gate and the honesty of the session records before tasks and implement.
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means a reviewer judged the requirement text meets the item; it does not mean the work is done. `/speckit-implement` reads these marks and does not change them.

## Control behavior

- [ ] CHK001 Is the budget step quantified (factor, rounding, floor) and limited to the selected bars? [Clarity, Spec §FR-001, Clarifications]
- [ ] CHK002 Are the diff contents (fields per note, counts per track) specified and tied to an independent comparison? [Completeness, Spec §FR-002]
- [ ] CHK003 Is the "nothing to thin" case defined with no proposal staged? [Edge Case, Spec §FR-005]
- [ ] CHK004 Are meter changes, drum lanes and locked-only selections addressed? [Coverage, Edge Cases]
- [ ] CHK005 Is the control's placement (shell, levels, menus) stated? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK006 Is the help text content (changes, keeps, ambiguity) specified? [Clarity, Spec §FR-006]

## Safety

- [ ] CHK007 Are locks, undo and stale-revision refusal requirements stated for accept? [Completeness, Spec §FR-003, FR-004]
- [ ] CHK008 Is it stated that the change goes only through a staged workspace proposal? [Consistency, Spec §FR-001]
- [ ] CHK009 Is the no-provider/no-network rule stated? [Safety, Spec §FR-011]
- [ ] CHK010 Are file-ownership limits stated so the feature does not edit generator, export or regeneration code owned by other handles? [Dependency, Gap]

## Approval gate

- [ ] CHK011 Are the approval record's location, fields and effect when absent defined? [Completeness, Spec §FR-008, Clarifications]
- [ ] CHK012 Is the case of no approval by round end defined? [Edge Case, Edge Cases]

## Session honesty

- [ ] CHK013 Are the session fields and the "not run" rule defined? [Completeness, Spec §FR-009]
- [ ] CHK014 Is the rule against agent-written sessions checkable? [Measurability, Spec §FR-009, Clarifications]
- [ ] CHK015 Are automated and human results kept apart with no quotas or counts? [Consistency, Spec §FR-010]

## Accessibility

- [ ] CHK016 Are keyboard reachability, accessible name and focus order requirements stated and tied to existing tests? [Coverage, Spec §FR-007, SC-005]
