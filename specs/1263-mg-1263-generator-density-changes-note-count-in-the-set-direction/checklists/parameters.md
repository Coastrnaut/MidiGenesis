# Parameter Behaviour and Compatibility Checklist: Generator density changes note count in the set direction

**Purpose**: Unit tests for the requirements of MG-1263
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 Are the density-taking strategies named exhaustively? [Completeness, Spec §Background, §Key Entities]
- [ ] CHK002 Are the parameter's range, default and "off" meaning specified? [Completeness, Spec §FR-001, §Edge Cases]
- [ ] CHK003 Are all surfaces that accept the parameter listed (CLI preview, MGL, role parameters)? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK004 Is the mapping from level to notes per beat stated as a formula? [Clarity, Spec §FR-002]
- [ ] CHK005 Is the fractional grid rule defined precisely enough to be reproduced (which beats get the extra step)? [Clarity, Spec §Clarifications]
- [ ] CHK006 Is "dev song" defined (command, bars, seed)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK007 Is the precedence between `density` and `density_level` stated once and consistently? [Consistency, Spec §Edge Cases]
- [ ] CHK008 Is the unchanged meaning of `density` (rounding and warning) consistent with FR-004 and US2? [Consistency, Spec §FR-004, §US2]

## Acceptance Criteria Quality

- [ ] CHK009 Are the strict (0.6 > 0.4) and monotone (0.2..0.8) criteria separated and bounded to seed 1? [Measurability, Spec §SC-001, §SC-003]
- [ ] CHK010 Is "no changed output" measurable through named pinned tests? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are out-of-range values and the level-1 boundary covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 Is the discovery lab's treatment of the new parameter stated? [Coverage, Spec §Edge Cases, Clarifications]
- [ ] CHK013 Is the rejected alternative (continuous `density`) recorded with its reason? [Assumption, Spec §Clarifications]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
