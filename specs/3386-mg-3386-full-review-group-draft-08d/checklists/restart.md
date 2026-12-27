# Restart Requirements Checklist: MG-3386

**Purpose**: Review the requirements for the incomplete cell state before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/cell-state.md)

`[x]` means a reviewer judged the requirement text sound; it says nothing about the implementation.

## The incomplete rule

- [x] CHK001 Is "incomplete" defined by which record states, which file and which comparison? [Clarity, Spec §FR-001] (reader acc0, 2026-12-23: right)
- [x] CHK002 Are both codes and their exact advice texts stated? [Completeness, Spec §FR-001, §FR-003, contract] (reader acc0, 2026-12-23: right)
- [x] CHK003 Are records without a reply (failed, refused) and derived files (joined text) excluded explicitly? [Coverage, Edge Cases] (reader acc0, 2026-12-23: right)
- [x] CHK004 Is the case of an unreadable reply file defined? [Edge Case, Spec Edge Cases] (reader acc0, 2026-12-23: right)

## Rule order

- [x] CHK005 Is the order relative to the uncertain, live-runner and recovery rules stated so one cell gets one state? [Consistency, data-model.md] (reader acc0, 2026-12-23: right)

## Readers

- [x] CHK006 Are all readers of the cell states named, with which of them change and which stay as they are? [Completeness, Clarifications Q4-Q5, plan Design] (reader acc0, 2026-12-23: right)
- [x] CHK007 Is the "needs a person" view of the watch stated for the new state? [Gap, plan Design] (reader acc0, 2026-12-23: right)

## Open count and exit

- [x] CHK008 Are the run's end state, code, exit number and message for incomplete cells stated? [Clarity, Spec §FR-002, Clarifications Q1] (gate 4c review 2026-12-25: outside reader: FR-002 and Clarifications 2026-12-22/23 state state incomplete, code factory.uncertain, exit 3 and the message; met)

## No resend

- [x] CHK009 Is it stated that a restarted run sends nothing for cells with an attempt, with where that holds on main? [Completeness, Spec §FR-004, Background] (reader acc0, 2026-12-23: right)
- [x] CHK010 Is `factory rerun --cell N` named as the only way to a new attempt? [Clarity, Spec §FR-003] (reader acc0, 2026-12-23: right)

## Read-only and byte identity

- [x] CHK011 Is it stated that reading the status writes, moves and deletes nothing? [Completeness, Spec §FR-005] (reader acc0, 2026-12-23: right)
- [x] CHK012 Is byte identity stated for folders whose replies are all present? [Completeness, Spec §FR-006] (reader acc0, 2026-12-23: right)

## Fixtures and planted faults

- [x] CHK013 Are the fixtures precise (which cell, which file removed or changed, which mock)? [Measurability, Spec §US1, §US2] (reader acc0, 2026-12-23: right)
- [x] CHK014 Are both planted faults named with the observable that catches them? [Measurability, plan Tests] (reader acc0, 2026-12-23: right)
- [x] CHK015 Is each source ask traced and the size stated? [Traceability, Spec AC table, plan Complexity] (reader acc0, 2026-12-23: right)

## Notes

- Boxes stay open for an independent reader; the author's review notes follow the review commit.

## Author review (2026-12-22, boxes left open for the reader)

- CHK001: FR-001. CHK002: FR-003 now gives both advice texts; codes in FR-001. CHK003, CHK004: Edge Cases.
- CHK005: FR-001 now states the rule order (also data-model.md).
- CHK006, CHK007: Clarifications Q5 corrected to name the watch and the studio page (it said nothing else changed).
- CHK008: FR-002, Q1. CHK009: FR-004, Background. CHK010: FR-003. CHK011: FR-005. CHK012: FR-006.
- CHK013: US1 and US2 Independent Tests. CHK014: plan Tests. CHK015: AC table, plan.
