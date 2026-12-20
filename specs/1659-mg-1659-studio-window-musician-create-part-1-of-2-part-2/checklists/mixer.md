# Mixer Requirements Quality Checklist: Exclusive solo

**Purpose**: Check that the exclusive-solo requirements are complete, clear and testable before tasks
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text good enough; it does not mean the code is done.

## Undo

- [x] CHK001 - Is the number of undo steps one action creates stated explicitly? [Clarity, Spec §FR-002]
- [x] CHK002 - Is "the earlier solo set" defined so that undo can be checked track by track? [Measurability, Spec §FR-003]
- [x] CHK003 - Is the undo step's visible name specified? [Completeness, Spec §FR-002]

## Refusals and edge cases

- [x] CHK004 - Are the refusal reasons for a missing track and for "already the only soloed track" both specified? [Coverage, Spec §FR-006, §FR-007]
- [x] CHK005 - Is it stated whether a refusal adds an undo step? [Edge Case, Spec §FR-006]
- [x] CHK006 - Is the behaviour for a muted or preview-muted chosen track defined? [Edge Case, Spec §Edge Cases, Clarifications]
- [x] CHK007 - Is the behaviour with no current row, or several selected rows, defined? [Edge Case, Spec §Edge Cases]

## Accessibility

- [x] CHK008 - Are keyboard routes to the action specified (no mouse needed)? [Coverage, Spec §FR-001, Clarifications]
- [x] CHK009 - Is the State column wording for silent tracks specified in words, not colour? [Clarity, Spec §FR-005]

## Scope and core rule

- [x] CHK010 - Are the values the action must not change listed? [Completeness, Spec §FR-004]
- [x] CHK011 - Is the Qt-free core placement of the solo rule stated as a requirement? [Consistency, Spec §FR-008, Plan]
- [x] CHK012 - Does the acceptance test name in the spec match the plan's registration? [Traceability, Spec §SC-003, Plan]

## Notes

- Reviewed 2026-12-20 against spec, plan and contract. CHK004 failed first (FR-006 gave no wording for the
  no-change refusal); FR-006 now names the text, matching contracts/exclusive-solo.md. All 12 items met.
