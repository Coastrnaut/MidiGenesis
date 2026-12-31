# Journey Requirements Quality Checklist: MG-2721

**Purpose**: Unit tests for the RP-178 journey requirements
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Coverage

- [x] CHK001 - Does the requirement list one step per residual fix (MG-829..834) plus MG-828, in a stated order? [Completeness, Spec §FR-001]
- [x] CHK002 - Is each step's expected result tied to its predecessor's acceptance? [Traceability, Spec §FR-002]
- [ ] **text changed 12-31, to be read again** CHK003 - Is the cross-step state (lock holding to the end) required? [Coverage, Spec §FR-003, §FR-009]

## Honesty

- [x] CHK004 - Is a step that cannot run required to fail rather than skip? [Clarity, Spec §FR-008]
- [ ] **text changed 12-31, to be read again** CHK005 - Is one planted reversion per step required, each failing at its own step? [Measurability, Spec §FR-005, §SC-002]
- [ ] **text changed 12-31, to be read again** CHK006 - Are the US1 narrative, FR-001 and FR-005 consistent about which MG-828 half the journey covers? [Consistency, Spec §US1, §FR-001, §FR-005]
- [x] CHK007 - Is "adds no new behaviour" stated so the feature cannot be read as reopening passed work? [Clarity, Spec §FR-007, §Assumptions]

## Boundary

- [x] CHK008 - Is the Qt-free versus studio-window boundary stated, with the GUI parts named for the split? [Coverage, Spec §Edge Cases]
- [ ] **text changed 12-31, to be read again** CHK009 - Are offline, mock-only and zero-spend constraints measurable? [Measurability, Spec §FR-004, §SC-003]
- [x] CHK010 - Is fixture immutability stated? [Coverage, Spec §FR-006]
- [x] CHK011 - Is a split proposed for the over-3-hour size? [Completeness, Spec §Notes]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
