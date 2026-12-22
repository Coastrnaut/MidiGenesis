# Presentation Requirements Quality Checklist: MG-1643

**Purpose**: Unit tests for the requirements of the recovery listing, reopen branch, move history and dropped notes
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Clarity

- [x] CHK001 - Are "last verified version", "beside its original" and "missing later work" defined in checkable terms? [Clarity, Spec §Input, FR-001] — Met: Input readings (beside, missing, and last verified added in this review) and FR-001.
- [x] CHK002 - Is the recognition rule for a section move stated so a reviewer can decide a case? [Clarity, Clarifications] — Met: Clarifications Q2 (one section leaves one place and enters another; every note shift explained).
- [x] CHK003 - Are the fields of a dropped-note report and its reason text specified? [Completeness, Spec §FR-006, Story 4] — Met: FR-006 and Story 4 scenario 1 (track, bar, beat, pitch, reason text).
- [x] CHK004 - Are the reopen messages for found, archived and missing branches specified? [Completeness, Spec §FR-003, Story 2] — Met: FR-003 now gives the three exact messages (added in this review).

## Coverage and Safety

- [x] CHK005 - Is it stated that recovery never replaces or changes the original or the copy? [Coverage, Spec §FR-002] — Met: FR-002.
- [x] CHK006 - Is it stated that reopening changes no head and leaves candidates pending? [Coverage, Spec §FR-004] — Met: FR-004 and Story 2 scenario 2.
- [x] CHK007 - Are unopenable copies, other song ids and two moves in one version addressed? [Edge Case, Spec §Edge Cases] — Met: Edge Cases (unopenable copy, other song id, two moves).
- [x] CHK008 - Does each acceptance item say which song kinds it covers? [Coverage, Spec §Edge Cases] — Met: Edge Cases song kinds line (AC-1..AC-3 workspace only; AC-4 both kinds).

## Acceptance and Replay

- [x] CHK009 - Are SC-001..SC-004 countable on planted songs, one per acceptance test? [Measurability, Spec §Success Criteria] — Met: SC-001..SC-004, one per test name in the Input.
- [x] CHK010 - Is it stated that stored songs and patches replay with identical music and that existing outputs keep their meaning? [Consistency, Spec §FR-007, Clarifications] — Met: FR-007 and Clarifications Q2-Q3 (diff output and receipt fields unchanged).

## Notes

- Items are judged one by one; each ticked item names the section that meets it.
