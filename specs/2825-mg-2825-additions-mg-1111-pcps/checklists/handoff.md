# Handoff Checklist: One album, from the automatic run to the exported files

**Purpose**: Check whether the requirements for the handoff proof are well written
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the requirement is written well enough, not that the work is done. Each item was read against spec and plan.

## Requirement Completeness

- [X] CHK001 Are all three commands of the handoff and their order named? [Completeness, Spec FR-001]
- [X] CHK002 Is every file that the export may write named? [Completeness, Spec User Story 2]
- [X] CHK003 Does a requirement cover the edge case of a folder that holds just one of the files? [Gap, Spec Edge Cases]

## Requirement Clarity

- [X] CHK004 Is "each pair exactly once" clear about the order of names? [Clarity, Clarifications]
- [X] CHK005 Is it clear that the verdicts themselves are not judged here? [Clarity, Clarifications]

## Requirement Consistency

- [X] CHK006 Do spec and plan compare the same two version lists? [Consistency, Spec FR-003]

## Acceptance Criteria Quality

- [X] CHK007 Are the expected numbers given (pairs, tracks, files)? [Measurability, Spec SC-001, SC-002]

## Dependencies & Assumptions

- [X] CHK008 Is the dependency on the version list of MG-3008 stated? [Dependency, Plan]
- [X] CHK009 Is it stated that the product should already pass? [Assumption]

## Notes

- CHK003: the edge case had no requirement; FR-005 now names it.
