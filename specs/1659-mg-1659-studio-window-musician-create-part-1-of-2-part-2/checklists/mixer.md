# Mixer Requirements Quality Checklist: Exclusive solo

**Purpose**: Check that the exclusive-solo requirements are complete, clear and testable before tasks
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text good enough; it does not mean the code is done.

## Undo

- [ ] CHK001 - Is the number of undo steps one action creates stated explicitly? [Clarity, Spec §FR-002]
- [ ] CHK002 - Is "the earlier solo set" defined so that undo can be checked track by track? [Measurability, Spec §FR-003]
- [ ] CHK003 - Is the undo step's visible name specified? [Completeness, Spec §FR-002]

## Refusals and edge cases

- [ ] CHK004 - Are the refusal reasons for a missing track and for "already the only soloed track" both specified? [Coverage, Spec §FR-006, §FR-007]
- [ ] CHK005 - Is it stated whether a refusal adds an undo step? [Edge Case, Spec §FR-006]
- [ ] CHK006 - Is the behaviour for a muted or preview-muted chosen track defined? [Edge Case, Spec §Edge Cases, Clarifications]
- [ ] CHK007 - Is the behaviour with no current row, or several selected rows, defined? [Edge Case, Spec §Edge Cases]

## Accessibility

- [ ] CHK008 - Are keyboard routes to the action specified (no mouse needed)? [Coverage, Spec §FR-001, Clarifications]
- [ ] CHK009 - Is the State column wording for silent tracks specified in words, not colour? [Clarity, Spec §FR-005]

## Scope and core rule

- [ ] CHK010 - Are the values the action must not change listed? [Completeness, Spec §FR-004]
- [ ] CHK011 - Is the Qt-free core placement of the solo rule stated as a requirement? [Consistency, Spec §FR-008, Plan]
- [ ] CHK012 - Does the acceptance test name in the spec match the plan's registration? [Traceability, Spec §SC-003, Plan]
