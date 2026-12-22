# Cleanup Safety Requirements Quality Checklist: MG-1836

**Purpose**: Unit tests for the requirements of the guarded worktree cleanup
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Clarity

- [x] CHK001 - Are "the backup", "worktree cleanup" and "song index" each defined? [Clarity, Spec §Input, Key Entities] — Met: Input (smallest testable reading) and Key Entities (song index, backup, report).
- [x] CHK002 - Is the path rule for finding a song in the backup stated? [Clarity, Spec §FR-001, Clarifications] — Met: FR-001 and Clarifications Q1 (path relative to the worktree root).
- [x] CHK003 - Are the two failure reasons named exactly? [Clarity, Spec §FR-002, Story 1] — Met: FR-002 now names `absent` and `sha256 differs` (added in this review); Story 1 scenarios 1-2.

## Safety

- [x] CHK004 - Is it stated that nothing is removed on any doubt (missing, differing, malformed, refused)? [Coverage, Spec §FR-002, FR-004] — Met: FR-002 and FR-004 (any doubt removes nothing; removal refusal reported, added in this review).
- [x] CHK005 - Is forced removal excluded? [Coverage, Spec §FR-003, Edge Cases] — Met: FR-003 (normal, non-forced removal) and Edge Cases.
- [x] CHK006 - Is the holdout rule stated for both folders? [Coverage, Spec §FR-005] — Met: FR-005 and Edge Cases (both folders).
- [x] CHK007 - Is the backup stated to be read only? [Coverage, Spec §FR-006] — Met: FR-006 and SC-004.

## Completeness

- [x] CHK008 - Are the exit codes stated for every outcome? [Completeness, Spec §Clarifications] — Met: Clarifications Q3 (0 removed, 1 stopped, 2 refused).
- [x] CHK009 - Is the no-index case stated? [Edge Case, Spec §Story 2] — Met: Story 2 scenario 2 (no index: 0 songs, removed).

## Acceptance

- [x] CHK010 - Are SC-001..SC-004 checkable with synthetic files only, and is the routine-use wording ruling named? [Measurability, Spec §Success Criteria, Assumptions] — Met: SC-001..SC-004 with synthetic files (Assumptions); CLAUDE.md wording ruling named (Assumptions).

## Notes

- Items are judged one by one; each ticked item names the section that meets it.
