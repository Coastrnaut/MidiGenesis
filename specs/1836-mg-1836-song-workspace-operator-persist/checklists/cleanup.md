# Cleanup Safety Requirements Quality Checklist: MG-1836

**Purpose**: Unit tests for the requirements of the guarded worktree cleanup
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Clarity

- [ ] CHK001 - Are "the backup", "worktree cleanup" and "song index" each defined? [Clarity, Spec §Input, Key Entities]
- [ ] CHK002 - Is the path rule for finding a song in the backup stated? [Clarity, Spec §FR-001, Clarifications]
- [ ] CHK003 - Are the two failure reasons named exactly? [Clarity, Spec §FR-002, Story 1]

## Safety

- [ ] CHK004 - Is it stated that nothing is removed on any doubt (missing, differing, malformed, refused)? [Coverage, Spec §FR-002, FR-004]
- [ ] CHK005 - Is forced removal excluded? [Coverage, Spec §FR-003, Edge Cases]
- [ ] CHK006 - Is the holdout rule stated for both folders? [Coverage, Spec §FR-005]
- [ ] CHK007 - Is the backup stated to be read only? [Coverage, Spec §FR-006]

## Completeness

- [ ] CHK008 - Are the exit codes stated for every outcome? [Completeness, Spec §Clarifications]
- [ ] CHK009 - Is the no-index case stated? [Edge Case, Spec §Story 2]

## Acceptance

- [ ] CHK010 - Are SC-001..SC-004 checkable with synthetic files only, and is the routine-use wording ruling named? [Measurability, Spec §Success Criteria, Assumptions]

## Notes

- Items are judged one by one; each ticked item names the section that meets it.
