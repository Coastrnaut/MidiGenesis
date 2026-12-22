# CLI Requirements Checklist: MG-2341

**Purpose**: Requirements-quality review of `mgl diff`
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned; `[x]` means the reviewer judged the requirement text satisfies the item.

## Requirement Completeness

- [x] CHK001 - Is every exit code (0, 2, 3, 4, 5) tied to a named case? [Completeness, Spec §FR-002..FR-004, contract]
- [x] CHK002 - Are the exact printed lines (`same:`, `- `, `+ `, `differ:`) specified? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK003 - Is the output stream for each line stated? [Completeness, Clarifications]

## Requirement Clarity

- [x] CHK004 - Is "semantically equal" defined in measurable terms? [Clarity, Spec §Key Entities, §Assumptions]
- [x] CHK005 - Is the order of removed and added lines at a change defined? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK006 - Is the "formatter unchanged" rule consistent between spec and plan? [Consistency, Spec §FR-005, plan Constraints]

## Acceptance Criteria Quality

- [x] CHK007 - Are the formatting-only pair kinds (spacing, comments, CRLF) named? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK008 - Are same-file, missing-file and oversized inputs covered? [Edge Case, Spec §Edge Cases]
- [x] CHK009 - Is the large-input behaviour of the line diff bounded and stated? [Edge Case, plan Complexity Tracking]
- [x] CHK010 - Is the reordered-lines behaviour stated? [Edge Case, Spec §Edge Cases]

## Non-Functional and Assumptions

- [x] CHK011 - Is determinism of the output stated? [Non-Functional, Spec §FR-006]
- [x] CHK012 - Are out-of-scope forms (JSON, quiet option) recorded? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
