# Requirements Quality Checklist: completion values and repairs

**Purpose**: review the requirements on what is offered and on repair safety before tasks
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement well written; it says nothing about the code.

## Completeness

- [ ] CHK001 Is it stated for each place kind (section, track block for a section, patch, harmony, top level) which bars count? [Spec §FR-001]
- [ ] CHK002 Is the set of durations defined (smallest value, dots, triplets, resolution)? [Spec §FR-003]
- [ ] CHK003 Is it defined which bars are left out because they already have an item? [Gap]
- [ ] CHK004 Are all seven conflict kinds named, with which place changes? [Spec §FR-006, §FR-007]

## Clarity and consistency

- [ ] CHK005 Is "the later place" defined the same way in the clarification and in FR-007? [Consistency]
- [ ] CHK006 Is the order of offered values stated for bars, durations and roles? [Spec §FR-002, §FR-004]
- [ ] CHK007 Does FR-004 (all roles, used ones first) agree with the clarification? [Consistency]

## Edge cases and safety

- [ ] CHK008 Is the behaviour for incomplete text, comments, strings and over 200 values stated? [Spec §Edge Cases]
- [ ] CHK009 Is it stated when no repair is offered (no safe edit, JSON plan)? [Spec §US2-3, §Edge Cases]
- [ ] CHK010 Is it stated that existing messages and codes stay unchanged? [Spec §FR-009]
- [ ] CHK011 Is it stated that nothing is sent and the plan changes only on Fix? [Spec §Assumptions]

## Measurability

- [ ] CHK012 Are SC-001 and SC-002 counts (places, plans, 95 percent) testable without a person? [Spec §SC-001, §SC-002]
- [ ] CHK013 Are the planted faults named? [Spec §SC-003]
