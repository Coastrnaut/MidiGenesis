# Warning Requirements Quality Checklist: MG-2213 Lock warning on tempo or key edits

**Purpose**: Reviewer check of the requirements for the lock warning before tempo, metre or key changes
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are all three lock forms (locked sections, region locks, locked tracks) named as in scope, and are single locked notes and chords explicitly excluded? [Completeness, Spec §FR-001, Assumptions]
- [ ] CHK002 - Is the content of each warning line specified (name, bars, reason, what changes, from which bar)? [Completeness, Spec §FR-002, Contract]
- [ ] CHK003 - Is the state after Cancel specified for the song, undo history, dirty flag and stored versions? [Completeness, Spec §FR-004]
- [ ] CHK004 - Is the result of Change anyway specified as identical to a commit without the warning? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 - Is "affected" defined by one stated timing rule, including changes made before the locked bars that still hold in them? [Clarity, Spec §Edge Cases, Plan §R2]
- [ ] CHK006 - Is the order of listed regions defined? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Are the button labels, the default button and the Escape behaviour stated? [Clarity, Spec §FR-003, Contract]

## Requirement Consistency

- [ ] CHK008 - Is the relation to the existing save-time lock refusals (MG-3558/MG-3561) stated without contradiction? [Consistency, Spec §Clarifications]
- [ ] CHK009 - Are undo, redo and restore treated consistently with MG-3561 (not asked)? [Consistency, Spec §Clarifications]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Do scenarios cover a key change and a tempo change, each reaching a different lock form? [Coverage, Spec §US1, US2]
- [ ] CHK011 - Are the no-prompt cases (note edits, changes outside locked bars, songs without locks) specified? [Coverage, Spec §US3, FR-006]
- [ ] CHK012 - Is coverage of every studio edit route (not one panel) a requirement? [Coverage, Spec §FR-007]
- [ ] CHK013 - Are hosts with no person to answer (agents, command line, tests without a confirmation) addressed? [Coverage, Spec §Edge Cases, Assumptions]
- [ ] CHK014 - Are unreadable stored region locks and empty locked tracks addressed? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK015 - Are the success criteria countable (prompts shown, prompts not shown, zero changes after Cancel)? [Measurability, Spec §SC-001..SC-003]
- [ ] CHK016 - Is a planted fault (the confirmation bypassed) named so the test can be shown to fail? [Acceptance Criteria, Spec §SC-004]

## Non-Functional

- [ ] CHK017 - Are accessibility requirements stated (plain text for screen readers, keyboard choice, accessible names)? [Accessibility, Spec §Edge Cases, Plan §Constitution Check]
- [ ] CHK018 - Is the listing required to stay in the Qt-free core? [Constraint, Spec §FR-008]

## Notes

- `/speckit-implement` reads checklist state; it does not change the markers.
