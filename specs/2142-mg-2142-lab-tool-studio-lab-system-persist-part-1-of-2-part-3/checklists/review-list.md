# Review list requirements

**Purpose**: Check that limits, order and the unchanged catalog are fully specified
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Completeness

- [ ] CHK001 Are the contents of a row fully named? [Completeness, Spec FR-003]
- [ ] CHK002 Is the empty list defined? [Completeness, Spec FR-002, US1 scenario 2]

## Clarity

- [ ] CHK003 Are both limits exact numbers with their boundary cases? [Clarity, Spec FR-001, Edge Cases]
- [ ] CHK004 Is the order unambiguous? [Clarity, Spec FR-002]
- [ ] CHK005 Is the meaning of "differentiated" settled? [Ambiguity, Assumptions]

## Consistency

- [ ] CHK006 Do the list and the failing check agree for pairs below 0.20? [Consistency, Spec FR-004, US1 scenario 4]

## Coverage

- [ ] CHK007 Is it stated that nothing in the catalog may change or be hidden? [Coverage, Spec FR-005, SC-002]
- [ ] CHK008 Is the state of the generated report until the final run stated? [Coverage, Assumptions]

## Measurability

- [ ] CHK009 Can the list be verified with planted values? [Measurability, Spec SC-001]
