# Handoff Checklist: One album, from the automatic run to the exported files

**Purpose**: Check whether the requirements for the handoff proof are well written
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the requirement is written well enough, not that the work is done. Each item was read against spec and plan.

## Requirement Completeness

- [ ] CHK001 Are all three commands of the handoff and their order named? [Completeness, Spec FR-001]
- [ ] CHK002 Is every file that the export may write named? [Completeness, Spec User Story 2]
- [ ] CHK003 Does a requirement cover the edge case of a folder that holds just one of the files? [Gap, Spec Edge Cases]

## Requirement Clarity

- [ ] CHK004 Is "each pair exactly once" clear about the order of names? [Clarity, Clarifications]
- [ ] CHK005 Is it clear that the verdicts themselves are not judged here? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK006 Do spec and plan compare the same two version lists? [Consistency, Spec FR-003]

## Acceptance Criteria Quality

- [ ] CHK007 Are the expected numbers given (pairs, tracks, files)? [Measurability, Spec SC-001, SC-002]

## Dependencies & Assumptions

- [ ] CHK008 Is the dependency on the version list of MG-3008 stated? [Dependency, Plan]
- [ ] CHK009 Is it stated that the product should already pass? [Assumption]
