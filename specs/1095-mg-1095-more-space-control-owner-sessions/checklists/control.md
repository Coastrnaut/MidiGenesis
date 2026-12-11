# Control and Sessions Requirements Quality Checklist: More space control and owner task sessions

**Purpose**: Test the written requirements for the control's behavior and safety, its approval gate and the honesty of the session records before tasks and implement.
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means a reviewer judged the requirement text meets the item; it does not mean the work is done. `/speckit-implement` reads these marks and does not change them.

## Control behavior

- [x] CHK001 Is the budget step quantified (factor, rounding, floor) and limited to the selected bars? [Clarity, Spec §FR-001, Clarifications]
- [x] CHK002 Are the diff contents (fields per note, counts per track) specified and tied to an independent comparison? [Completeness, Spec §FR-002]
- [x] CHK003 Is the "nothing to thin" case defined with no proposal staged? [Edge Case, Spec §FR-005]
- [x] CHK004 Are meter changes, drum lanes and locked-only selections addressed? [Coverage, Edge Cases]
- [x] CHK005 Is the control's placement (shell, levels, menus) stated? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK006 Is the help text content (changes, keeps, ambiguity) specified? [Clarity, Spec §FR-006]

## Safety

- [x] CHK007 Are locks, undo and stale-revision refusal requirements stated for accept? [Completeness, Spec §FR-003, FR-004]
- [x] CHK008 Is it stated that the change goes only through a staged workspace proposal? [Consistency, Spec §FR-001]
- [x] CHK009 Is the no-provider/no-network rule stated? [Safety, Spec §FR-011]
- [x] CHK010 Are file-ownership limits stated so the feature does not edit generator, export or regeneration code owned by other handles? [Dependency, Gap]

## Approval gate

- [x] CHK011 Are the approval record's location, fields and effect when absent defined? [Completeness, Spec §FR-008, Clarifications]
- [x] CHK012 Is the case of no approval by round end defined? [Edge Case, Edge Cases]

## Session honesty

- [x] CHK013 Are the session fields and the "not run" rule defined? [Completeness, Spec §FR-009]
- [x] CHK014 Is the rule against agent-written sessions checkable? [Measurability, Spec §FR-009, Clarifications]
- [x] CHK015 Are automated and human results kept apart with no quotas or counts? [Consistency, Spec §FR-010]

## Accessibility

- [x] CHK016 Are keyboard reachability, accessible name and focus order requirements stated and tied to existing tests? [Coverage, Spec §FR-007, SC-005]

## Review notes (2026-12-11)

All 16 met after one fix: CHK010 failed because the plan factored the thinning out of
`src/generators/rhythm_arrangement.cpp`, a file F23 does not own. FR-012 now limits the edits, and the plan reuses the
rule without editing that file, guarded by a parity test. The rest were met as written (CHK001, CHK005, CHK011 and
CHK014 through the clarifications; CHK004 and CHK012 through the edge cases).
