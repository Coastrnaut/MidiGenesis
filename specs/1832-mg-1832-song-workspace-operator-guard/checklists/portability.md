# Portability Requirements Quality Checklist: MG-1832

**Purpose**: Unit tests for the requirements of the archive cross-machine round trip
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Clarity and Completeness

- [x] CHK001 - Is "another machine" defined in a way a test can reproduce? [Clarity, Spec §Assumptions] — Met: Assumptions (fresh folder tree with only the archive; source deleted) and Clarifications.
- [x] CHK002 - Is the compared "score hash" named precisely (which value, which versions)? [Clarity, Clarifications, FR-001] — Met: Clarifications Q2 (each branch head's recorded content hash) and FR-001.
- [x] CHK003 - Are the refused manifest cases (missing, zero, newer) each specified with their outcome? [Completeness, Spec §FR-002, Edge Cases] — Met: FR-002 and Story 2 (missing, zero) plus Edge Cases (newer).
- [x] CHK004 - Is it stated what already exists on main and what is new? [Completeness, Spec §Input] — Met: Input (Already implemented on main, then Missing).

## Coverage

- [x] CHK005 - Is "nothing created" on refusal stated as a requirement? [Coverage, Spec §FR-002] — Met: FR-002 (creating nothing) and Story 2 scenario 1.
- [x] CHK006 - Are all branch heads covered, not only main? [Coverage, Spec §FR-001, Story 1] — Met: FR-001 (every branch head) and Story 1 scenario 1.
- [x] CHK007 - Is the song-kind scope stated? [Coverage, Spec §Edge Cases] — Met: Edge Cases (workspace songs only).
- [x] CHK008 - Is the no-network rule stated? [Coverage, Spec §FR-004] — Met: FR-004.

## Acceptance

- [x] CHK009 - Are SC-001..SC-003 countable in one test run? [Measurability, Spec §Success Criteria] — Met: SC-001..SC-003 (2 heads, 2 manifests, 1 fingerprint).
- [x] CHK010 - Is the test-only nature and what happens if a fault is found stated? [Scope, Spec §Assumptions, Plan Constraints] — Met: Assumptions: test-only, and a found fault is fixed under this id with the format unchanged (added in this review).

## Notes

- Items are judged one by one; each ticked item names the section that meets it.
