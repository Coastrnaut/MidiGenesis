# Live-Run Safety Checklist: Factory status live send (MG-3772)

**Purpose**: Unit tests for the requirements on status and rerun while a runner is live
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is "live runner" defined by a rule that names same-host and other-host cases and the heartbeat age? [Completeness, Spec §Assumptions, §Edge Cases]
- [x] CHK002 - Are the shown state, class and next action specified for a sending cell with a live runner? [Completeness, Spec §FR-001]
- [x] CHK003 - Are status, watch and the needs-a-person list all covered? [Completeness, Spec §FR-001, §FR-003]

## Requirement Clarity

- [x] CHK004 - Is "no rerun hint" stated as a measurable absence (no line advises `factory rerun`)? [Clarity, Spec §SC-001]
- [x] CHK005 - Is the refusal of a rerun on a live run named by its diagnostic code and its moment (before any send)? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK006 - Is the unchanged behaviour without a live runner stated so AC-2 and FR-002 agree? [Consistency, Spec §FR-002, §US1]
- [x] CHK007 - Is it stated that the runner's own decisions do not change, so the display change cannot alter what is sent? [Consistency, Spec §FR-006]

## Scenario and Edge Case Coverage

- [x] CHK008 - Are an unreadable lock, a dead holder, an old heartbeat and an existing recovery record each covered? [Coverage, Spec §Edge Cases]
- [x] CHK009 - Is a hung live send still covered by the stall alarm? [Coverage, Spec §Clarifications]

## Non-Functional

- [x] CHK010 - Is it required that no test sends anything? [Spec §FR-007, §SC-004]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
