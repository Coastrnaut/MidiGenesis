# Retry requirements

**Purpose**: Check that seed choice, comparison and the stop rules are fully specified
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Completeness

- [X] CHK001 Is it defined for which rows the action is offered? [Completeness, Spec FR-001]
- [X] CHK002 Are all outcomes of a try given a message? [Completeness, Spec FR-004, Edge Cases]

## Clarity

- [X] CHK003 Is "different" measurable? [Clarity, Spec FR-004]
- [X] CHK004 Is "unused seed" defined over a clear set? [Clarity, Spec FR-002]
- [X] CHK005 Is the number of tries a fixed number? [Clarity, Spec FR-005, SC-002]

## Consistency

- [X] CHK006 Do the retry rules agree with consent and spending rules? [Consistency, Spec FR-006, FR-007]
- [X] CHK007 Do the stories agree that earlier jobs stay unchanged? [Consistency, Spec FR-008, US1 scenario 4]

## Coverage

- [X] CHK008 Are read-only, busy, cancelled and another engine covered? [Coverage, Edge Cases]
- [X] CHK009 Is the case of an engine that ignores the seed covered? [Coverage, US2 scenario 1]
- [X] CHK010 Are keyboard and accessible name requirements stated? [Coverage, Spec FR-009]

## Assumptions

- [X] CHK011 Is the meaning of "take" stated? [Assumption, Input]

## Review 2026-12-12

Each item was read against spec.md, plan.md and the contracts.

- CHK001: Met: selected rows marked as duplicates only.
- CHK002: Met: different, same, not comparable, not stored.
- CHK003: Met: the existing comparison of notes, against every stored variant of the task.
- CHK004: Met: all variants of the task.
- CHK005: Met: 3 per duplicate.
- CHK006: Met: one request per use, same state as Generate.
- CHK007: Met.
- CHK008: Met.
- CHK009: Met.
- CHK010: Met.
- CHK011: Met: a generated variant, not a recorded MIDI take.
