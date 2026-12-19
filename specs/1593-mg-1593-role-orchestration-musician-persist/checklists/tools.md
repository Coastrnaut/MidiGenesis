# Tool Option Requirements Checklist: Role tool turns and role tools off (MG-1593)

**Purpose**: Requirements quality before implementation
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

**Review Ownership**: Mark an item `[x]` only when the reviewer determines the requirements-quality criterion is satisfied.

## Completeness and Clarity

- [x] CHK001 Are the turn limits and default stated with numbers? [Clarity, Spec §FR-001]
- [x] CHK002 Is the tools-off reference behaviour stated measurably (tool definitions count, turns per role)? [Measurability, Spec §FR-002]
- [x] CHK003 Is the exact arm wording for both arms given? [Clarity, Spec §FR-003]
- [x] CHK004 Is every refused combination listed with its reason text and the "nothing sent" outcome? [Completeness, Spec §US3, FR-005]

## Consistency and Coverage

- [x] CHK005 Is the count of refused combinations consistent across stories, FR-005 and SC-002? [Consistency]
- [x] CHK006 Is the resume behaviour (no arm mixing) consistent with the refusal list? [Consistency, Spec §Clarifications]
- [x] CHK007 Are older resume records without the setting covered? [Edge Case, Spec §FR-004]
- [x] CHK008 Is the accessible name of the new control required? [Accessibility, Spec §FR-006]
- [x] CHK009 Is the never-pooled rule tied to a recorded label rather than left implicit? [Traceability, Spec §Assumptions]

## Notes

- Reviewed against spec.md and plan.md.
