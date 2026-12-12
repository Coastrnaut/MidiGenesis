# Warning Checklist: changed harmony under a prepared part

**Purpose**: Requirements quality of a warning that must be exact and must change nothing
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Completeness

- [X] CHK001 Are all approval paths that must warn listed, and the ones left out named? [Completeness, Spec Â§FR-005, Assumptions]
- [X] CHK002 Is the content of the warning specified (what changed, which bars, numbering)? [Completeness, Spec Â§FR-002]
- [X] CHK003 Is the case without a readable base version specified? [Completeness, Spec Â§Edge Cases]

## Clarity

- [X] CHK004 Is "the bars of the part" defined for scoped and for whole-song results? [Clarity, Spec Â§Key Entities]
- [X] CHK005 Is "changed harmony" defined rather than left to judgement? [Clarity, Spec Â§FR-006]

## Consistency

- [X] CHK006 Do the requirements avoid any contradiction between warning and refusing? [Consistency, Spec Â§FR-004, Clarifications]
- [X] CHK007 Is the unchanged text of the existing refusal required consistently? [Consistency, Spec Â§FR-003]

## Measurability and coverage

- [X] CHK008 Can exactness of the bars be measured? [Measurability, Spec Â§SC-002]
- [X] CHK009 Are the false-alarm cases covered (outside the bars, changed back, no note)? [Coverage, Spec Â§US1-3, US1-4, Edge Cases]
- [X] CHK010 Is "nothing committed" measurable? [Measurability, Spec Â§SC-001]
- [X] CHK011 Is access by keyboard and screen reader required? [Coverage, Spec Â§FR-007]

## Review 2026-12-12

Each item was read against spec.md, plan.md and the contracts.

- CHK001: Met: four paths are listed; the workbench, text editor and candidate promotion are named with the reason.
- CHK002: Met: chords or key, every changed bar, counted from 1.
- CHK003: Met: the existing refusal, no guess.
- CHK004: Met: declared bars, else first to last changed bar.
- CHK005: Met: the rules of the existing context check are used.
- CHK006: Met: the refusal stays; the warning only adds a reason.
- CHK007: Met: word for word without a finding; with one, a sentence is added.
- CHK008: Met: 0 missing, 0 extra in planted cases.
- CHK009: Met: each has a scenario or an edge case.
- CHK010: Met: equal number of stored versions.
- CHK011: Met: the text goes into status text they already reach.
