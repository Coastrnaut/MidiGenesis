# Progress checklist: Each stage of a compose reports its progress and time

**Purpose**: Review whether progress, time and "deferred" are pinned down
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer found the requirement well written; it does not mean the work is done.

## Clarity

- [x] CHK001 Are the fields of a stage report listed? [Clarity, Spec FR-002]
- [x] CHK002 Is "deferred" defined apart from "failed" and "not accepted"? [Clarity, Spec Background, FR-003]
- [x] CHK003 Are the moments of a report fixed (start, during, end)? [Clarity, Spec FR-001]
- [x] CHK004 Is the unit of the review stage stated? [Clarity, Spec FR-004]

## Consistency and coverage

- [x] CHK005 Is there a sum rule that ties the counts together and to the list of remaining parts? [Consistency, Spec FR-004]
- [x] CHK006 Are empty stages, a switched-off review and a refused compose covered? [Edge cases, Spec Edge Cases]
- [x] CHK007 Is the split between message lines and data output stated? [Completeness, Spec FR-005]
- [x] CHK008 Is the unchanged default a requirement with a criterion? [Consistency, Spec FR-006, SC-003]

## Honesty

- [x] CHK009 Are the planted reports named? [Traceability, Spec SC-004]
- [x] CHK010 Is the assistant tool's absence explained? [Scope, Spec Assumptions]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
- Reviewed 2026-12-21 against spec, plan and contracts/progress.md: 10 of 10 met.
