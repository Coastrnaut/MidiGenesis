# Keyboard access checklist: MG-3837

**Purpose**: are the requirements for menu letters and Tab access complete and clear?
**Created**: 2026-12-21
**Note**: a tick means that the reviewer found the requirement well written; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 Are the kinds of controls that can carry a letter listed? [Completeness, research R4]
- [x] CHK002 Are pages, docked and floating docks, and dialogs each covered or excluded? [Coverage, Spec FR-001, FR-004]
- [x] CHK003 Is it stated what a control keeps when it loses its letter? [Completeness, Spec FR-003]
- [x] CHK004 Are texts that change later covered? [Edge Case, Spec FR-005]

## Requirement Clarity and Consistency

- [x] CHK005 Is the source of the menu letters defined, also for a translated menu? [Clarity, Spec FR-002]
- [x] CHK006 Is "opens" bound to a number of presses? [Clarity, Spec SC-001]
- [x] CHK007 Are underlined letters and panel shortcuts told apart, with the one known clash decided? [Consistency, Spec FR-006]

## Acceptance Criteria Quality

- [x] CHK008 Can the Tab and spoken name requirement be measured on named fields? [Measurability, Spec SC-002]
- [x] CHK009 Is a planted fault named for each acceptance criterion? [Measurability, Spec US1, US2]

## Dependencies & Assumptions

- [x] CHK010 Is the platform without access letters stated? [Assumption, Spec Assumptions]

## Notes

Reviewed 2026-12-21 by the feature agent against spec.md and research.md: every item is met by the section it names. CHK001 is met by
research R4 only; the spec speaks of controls in general, which is wide enough.
