# Keyboard access checklist: MG-3837

**Purpose**: are the requirements for menu letters and Tab access complete and clear?
**Created**: 2026-12-21
**Note**: a tick means that the reviewer found the requirement well written; it says nothing about the code.

## Requirement Completeness

- [ ] CHK001 Are the kinds of controls that can carry a letter listed? [Completeness, research R4]
- [ ] CHK002 Are pages, docked and floating docks, and dialogs each covered or excluded? [Coverage, Spec FR-001, FR-004]
- [ ] CHK003 Is it stated what a control keeps when it loses its letter? [Completeness, Spec FR-003]
- [ ] CHK004 Are texts that change later covered? [Edge Case, Spec FR-005]

## Requirement Clarity and Consistency

- [ ] CHK005 Is the source of the menu letters defined, also for a translated menu? [Clarity, Spec FR-002]
- [ ] CHK006 Is "opens" bound to a number of presses? [Clarity, Spec SC-001]
- [ ] CHK007 Are underlined letters and panel shortcuts told apart, with the one known clash decided? [Consistency, Spec FR-006]

## Acceptance Criteria Quality

- [ ] CHK008 Can the Tab and spoken name requirement be measured on named fields? [Measurability, Spec SC-002]
- [ ] CHK009 Is a planted fault named for each acceptance criterion? [Measurability, Spec US1, US2]

## Dependencies & Assumptions

- [ ] CHK010 Is the platform without access letters stated? [Assumption, Spec Assumptions]

## Notes
