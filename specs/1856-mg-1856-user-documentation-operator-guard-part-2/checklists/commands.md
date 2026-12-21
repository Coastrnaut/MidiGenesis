# Documented Commands Requirements Quality Checklist: MG-1856

**Purpose**: Unit tests for the requirements of host-tagged, offline documented commands
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.
Reviewed by the feature agent right after generation (lead brief: every item reviewed before analyze).

## Requirement Completeness

- [x] CHK001 Are the pages in scope named exactly? [Completeness, Spec §FR-001]
- [x] CHK002 Are the programs that count as product console tools named exactly? [Completeness, Spec §FR-001]
- [x] CHK003 Is the fate of every kind of untagged command block stated (run example or usage synopsis)? [Completeness, Spec §FR-006]
- [x] CHK004 Is the known wrong command (`midigenesis studio export`) and its correction stated? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 Is the host tag's form and its allowed values defined? [Clarity, Spec §FR-001, Key Entities]
- [x] CHK006 Is "needs the network" defined by concrete options and values? [Clarity, Spec §FR-003]
- [x] CHK007 Is "documented exit code" tied to a written marker in the block? [Clarity, Spec §FR-002]
- [x] CHK008 Is what a usage synopsis may and may not contain stated? [Clarity, Spec §FR-004, Edge Cases]

## Requirement Consistency

- [x] CHK009 Is the host filter's effect on the existing documentation check consistent with the new test's scope? [Consistency, Clarifications, Assumptions]
- [x] CHK010 Is the boundary with MG-3784 (build commands) consistent across input, edge cases and scope? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK011 Are the pass condition and summary content of `docs.documented_commands_run` stated? [Measurability, Spec §FR-005]
- [x] CHK012 Is each new defect class covered by a planted self-test case? [Coverage, Spec §FR-007, §SC-003]

## Edge Cases and Constraints

- [x] CHK013 Are window programs, test harness programs and inline command mentions explicitly out of scope? [Edge Case, Spec §Edge Cases, Clarifications]
- [x] CHK014 Are "no new docs file" and "plain English" stated as constraints? [Constraint, Spec §FR-008]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
