# Usage Equality Requirements Checklist: MGL usage text equals the README block (MG-1719)

**Purpose**: Requirements-quality review of the usage/README equality
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied.

## Clarity

- [ ] CHK001 Is "equal" defined precisely (indent removed, line for line, same count)? [Clarity, Spec §FR-001, data-model.md]
- [ ] CHK002 Is "the usage text" bounded (what is excluded before it)? [Clarity, Spec §Scope, Edge Cases]
- [ ] CHK003 Is the README block located unambiguously (file, heading, which fence)? [Clarity, Clarifications]

## Completeness

- [ ] CHK004 Is the failure output (first differing line with both texts) specified? [Completeness, Spec §FR-002]
- [ ] CHK005 Is the planted difference and its expected report specified? [Completeness, Spec §FR-003]
- [ ] CHK006 Is the case of a missing heading or block specified? [Edge Case, Spec §Edge Cases]

## Consistency

- [ ] CHK007 Is the direction of change (README follows the tool, usage unchanged) consistent across spec and research? [Consistency, Spec §FR-004, research.md R1]
- [ ] CHK008 Are line-ending and trailing-space rules stated? [Consistency, Spec §Edge Cases]

## Coverage

- [ ] CHK009 Is the subcommand count measurable so a missing one is visible? [Measurability, Spec §SC-003]
- [ ] CHK010 Are the other readers of the old block considered? [Dependency, research.md R2]

## Notes

- `/speckit-implement` reads these markers and does not change them.
