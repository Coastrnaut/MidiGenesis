# Warning Checklist: changed harmony under a prepared part

**Purpose**: Requirements quality of a warning that must be exact and must change nothing
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Completeness

- [ ] CHK001 Are all approval paths that must warn listed, and the ones left out named? [Completeness, Spec Â§FR-005, Assumptions]
- [ ] CHK002 Is the content of the warning specified (what changed, which bars, numbering)? [Completeness, Spec Â§FR-002]
- [ ] CHK003 Is the case without a readable base version specified? [Completeness, Spec Â§Edge Cases]

## Clarity

- [ ] CHK004 Is "the bars of the part" defined for scoped and for whole-song results? [Clarity, Spec Â§Key Entities]
- [ ] CHK005 Is "changed harmony" defined rather than left to judgement? [Clarity, Spec Â§FR-006]

## Consistency

- [ ] CHK006 Do the requirements avoid any contradiction between warning and refusing? [Consistency, Spec Â§FR-004, Clarifications]
- [ ] CHK007 Is the unchanged text of the existing refusal required consistently? [Consistency, Spec Â§FR-003]

## Measurability and coverage

- [ ] CHK008 Can exactness of the bars be measured? [Measurability, Spec Â§SC-002]
- [ ] CHK009 Are the false-alarm cases covered (outside the bars, changed back, no note)? [Coverage, Spec Â§US1-3, US1-4, Edge Cases]
- [ ] CHK010 Is "nothing committed" measurable? [Measurability, Spec Â§SC-001]
- [ ] CHK011 Is access by keyboard and screen reader required? [Coverage, Spec Â§FR-007]
