# History Requirements Quality Checklist: MG-1642

**Purpose**: Unit tests for the requirements of change source, restored label, merge bases and compare by id
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Clarity

- [x] CHK001 - Is "came from a merged branch" defined by a rule that can be checked on a history? [Clarity, Spec §FR-001, Clarifications] — Met: FR-001 and Clarifications Q1 (reachable from a later parent, not from the first parent).
- [x] CHK002 - Is "candidate base" defined so that a criss-cross gives a known count? [Clarity, Spec §Input, FR-004] — Met: Input reading (common ancestor not an ancestor of another) and FR-004; Story 3 scenario 2 gives 2.
- [x] CHK003 - Are the label texts for an original and a restored copy specified exactly? [Clarity, Spec §FR-002] — Met: FR-002 gives both texts; the re-restore suffix was added in this review (Edge Cases now match).
- [x] CHK004 - Is it stated how versions are matched when two histories are compared? [Clarity, Clarifications] — Met: Clarifications Q2 (by version id; song ids must match).

## Coverage

- [x] CHK005 - Are refusals specified for unrelated sides (merge report, history comparison) and unknown references? [Coverage, Spec §FR-003, FR-004, FR-005] — Met: FR-003 (unrelated songs), FR-004 (no common version), FR-005 (unknown reference).
- [x] CHK006 - Is "no fallback to the newest version" stated as a requirement? [Coverage, Spec §FR-005, Story 4] — Met: FR-005 and Story 4 scenario 3.
- [x] CHK007 - Are archived and removed branches, re-restores and many bases addressed? [Edge Case, Spec §Edge Cases] — Met: Edge Cases; FR-001 now states archived and removed branches are named and marked (added in this review).
- [x] CHK008 - Is the song-kind scope and the read-only nature of all four actions stated? [Coverage, Spec §Edge Cases, FR-007] — Met: Edge Cases (workspace songs only; read-only) and FR-007.

## Acceptance and Scope

- [x] CHK009 - Are SC-001..SC-004 countable on planted songs, one per acceptance test? [Measurability, Spec §Success Criteria] — Met: SC-001..SC-004, one per test name in the Input.
- [x] CHK010 - Are the GUI split and the proposed split stated with which acceptance items each holds? [Scope, Spec §Assumptions] — Met: Assumptions (MG-1642-gui contents; MG-1642 = AC-3, AC-5; MG-1642b = AC-1, AC-2).

## Notes

- Items are judged one by one; each ticked item names the section that meets it.
