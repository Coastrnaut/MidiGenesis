# Task Graph Requirements Checklist: Optional tasks with a planned fallback (MG-1591)

**Purpose**: Requirements quality before implementation
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

**Review Ownership**: Mark an item `[x]` only when the reviewer determines the requirements-quality criterion is satisfied.

## Completeness

- [x] CHK001 Is "skipped" defined in terms of an existing task state? [Clarity, Spec §FR-006]
- [x] CHK002 Are the limits of the fallback text stated (length, required only for optional tasks)? [Completeness, Spec §FR-001, Edge Cases]
- [x] CHK003 Is the content of a blocked reason specified (each prerequisite, its state, "required" wording)? [Clarity, Spec §FR-003]
- [x] CHK004 Is the refusal code of a blocked start named? [Completeness, Spec §FR-004]

## Consistency and Coverage

- [x] CHK005 Do FR-002 and the Clarifications agree that only a skip (not a failure) uses the fallback? [Consistency]
- [x] CHK006 Is backward compatibility of saved plans stated measurably? [Measurability, Spec §FR-005, SC-003]
- [x] CHK007 Are unknown keys and invalid fallbacks covered as edge cases? [Coverage, Spec §Edge Cases]
- [x] CHK008 Are carried rows outside scope listed? [Scope, Spec §Assumptions]

## Notes

- Reviewed against spec.md, plan.md and contracts/task-dag-optional.md.
