# Messages Requirements Quality Checklist: MG-1713

**Purpose**: Unit tests for the requirements of the error, option and refusal messages
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirements-quality criterion met; it does not mean the code is done.

## Completeness

- [x] CHK001 - Is "appears once" defined for errors with and without a field path? [Completeness, Spec §FR-001, §Edge Cases]
- [x] CHK002 - Are all three missing-value forms (last argument, empty, another option) specified for both value options? [Completeness, Spec §FR-003]
- [x] CHK003 - Is the exact refusal wording naming the flag given? [Completeness, Spec §FR-004, contracts/messages.md]

## Clarity

- [x] CHK004 - Is "another option" bounded so a folder name starting with a single dash stays valid? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is the exit code for every missing-value case stated? [Clarity, Spec §FR-003]

## Consistency

- [x] CHK006 - Is the hint requirement consistent with the earlier refusal check that the capability stays named? [Consistency, Spec §FR-004, §Clarifications]
- [x] CHK007 - Does "general server unchanged" agree with the plan's default hint value? [Consistency, Spec §FR-004, Plan §Summary]

## Coverage

- [x] CHK008 - Are multi-issue validation errors kept out of the "once" change explicitly? [Coverage, Spec §FR-002]
- [x] CHK009 - Is a planted variant defined for the refusal hint? [Coverage, Spec §User Story 3]

## Measurability

- [x] CHK010 - Are the success criteria countable? [Measurability, Spec §SC-001..003]
