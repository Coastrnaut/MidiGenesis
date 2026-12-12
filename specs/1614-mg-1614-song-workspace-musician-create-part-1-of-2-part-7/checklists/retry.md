# Retry requirements

**Purpose**: Check that seed choice, comparison and the stop rules are fully specified
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Completeness

- [ ] CHK001 Is it defined for which rows the action is offered? [Completeness, Spec FR-001]
- [ ] CHK002 Are all outcomes of a try given a message? [Completeness, Spec FR-004, Edge Cases]

## Clarity

- [ ] CHK003 Is "different" measurable? [Clarity, Spec FR-004]
- [ ] CHK004 Is "unused seed" defined over a clear set? [Clarity, Spec FR-002]
- [ ] CHK005 Is the number of tries a fixed number? [Clarity, Spec FR-005, SC-002]

## Consistency

- [ ] CHK006 Do the retry rules agree with consent and spending rules? [Consistency, Spec FR-006, FR-007]
- [ ] CHK007 Do the stories agree that earlier jobs stay unchanged? [Consistency, Spec FR-008, US1 scenario 4]

## Coverage

- [ ] CHK008 Are read-only, busy, cancelled and another engine covered? [Coverage, Edge Cases]
- [ ] CHK009 Is the case of an engine that ignores the seed covered? [Coverage, US2 scenario 1]
- [ ] CHK010 Are keyboard and accessible name requirements stated? [Coverage, Spec FR-009]

## Assumptions

- [ ] CHK011 Is the meaning of "take" stated? [Assumption, Input]
