# Requirements review checklist: region-lock scope option, parity map change and golden test (MG-2107)

**Purpose**: Unit tests for the requirements of this feature (spec, plan, contract) before tasks
**Created**: 2026-12-19

`[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement completeness

- [x] CHK001 - Are all five panel scopes given a CLI form, with the default stated? [Completeness, Spec §FR-001]
- [x] CHK002 - Is each scope's required and refused option set (section, bars, tracks) specified? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the catalogue/schema and docs update required, with generated files regenerated rather than hand-edited? [Completeness, Spec §FR-004, §Clarifications]
- [x] CHK004 - Is the parity map change complete (both commands, GUI hop, golden cases, `lock list` status)? [Completeness, Spec §FR-005]

## Requirement clarity

- [x] CHK005 - Is the panel's bar numbering (1-based, inclusive) mapped exactly to the CLI's (0-based, exclusive)? [Clarity, data-model.md, Spec §Clarifications]
- [x] CHK006 - Is the compared state of the golden defined field by field? [Clarity, Spec §FR-006]
- [x] CHK007 - Is it stated how the panel is driven (its form widgets and buttons, offscreen)? [Clarity, Spec §Clarifications]

## Consistency and coverage

- [x] CHK008 - Do the spec, contract and data model agree on which scopes refuse `--tracks` and which require it? [Consistency, contracts/cli.md]
- [x] CHK009 - Are unknown sections, duplicate section names, out-of-song bars and old calls without `--scope` covered? [Edge Case, Spec §Edge Cases]
- [x] CHK010 - Is removal covered for every scope added (five adds, five removes)? [Coverage, Spec §FR-003, §FR-006]

## Acceptance and non-functional

- [x] CHK011 - Is the acceptance outcome binary and named (any difference fails the named test)? [Measurability, Spec §FR-006, §SC]
- [x] CHK012 - Is the offline/offscreen constraint stated? [Non-Functional, Spec §FR-007]
- [x] CHK013 - Is the Qt-free core constraint kept (core unchanged, Qt only in the test and GUI)? [Constraint, plan.md]

## Notes

- Reviewed 2026-12-19; CHK004 needed FR-005 to name the golden cases and the `lock list` status (added).
- `/speckit-implement` reads this state; it does not change the markers.
