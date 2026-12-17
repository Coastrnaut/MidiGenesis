# Binding Requirements Checklist: MG-3652

**Purpose**: Unit tests for the binding requirements
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

- [x] CHK001 - Is every field of the record listed with its type? [Completeness, Spec §FR-001, data-model]
- [x] CHK002 - Is the label list closed and the strict-pass condition stated for both writer and checker? [Clarity, Spec §FR-002]
- [x] CHK003 - Is the atomic write order (temporary names, binding last) and the no-replace rule stated? [Completeness, Spec §FR-003]
- [x] CHK004 - Are the exact bytes the verdict hash covers defined? [Clarity, Clarifications]
- [x] CHK005 - Is every refusal code tied to a scenario or edge case? [Coverage, Spec §US2, Edge Cases]
- [x] CHK006 - Is the comparison scope when options are omitted defined? [Clarity, Clarifications]
- [x] CHK007 - Is the post-step's use of the check and its hold mapping consistent with MG-3657? [Consistency, Spec §FR-005, Clarifications]
- [x] CHK008 - Is the F29 aggregate scope (outside the repository, documented call) stated without claiming a repo change? [Scope, Spec §FR-006]
- [x] CHK009 - Are the planted test cases of AC-4 measurable? [Measurability, Spec §SC-001]
- [x] CHK010 - Are offline and no-provider rules stated? [Non-functional, Spec §FR-007]
- [x] CHK011 - Is the Python/C++ split explicit? [Consistency, plan]

## Notes

- Reviewed 2026-12-17; all met.
