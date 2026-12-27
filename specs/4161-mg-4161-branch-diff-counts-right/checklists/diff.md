# Requirements Quality Checklist: Branch diff counts right (MG-4161)

**Purpose**: Unit tests for the requirements of the diff and merge agreement fixes
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is "equal content" defined field by field for the pairing of renumbered notes? [Completeness, Spec §Input readings] — Met: Input readings: track, start, length, pitch, loudness, release velocity, articulation, motif (plan adds lock).
- [x] CHK002 - Is the order of pairing defined when several equal notes share one place? [Edge Case, Spec §Edge Cases] — Met: Edge Cases: each removed note pairs with at most one added note, in note-number order.
- [x] CHK003 - Are the setting names that count listed, and the entries that do not count named? [Completeness, Spec §FR-003, Clarifications] — Met: FR-003 and Clarification 2 (amended after MG-4159): every stored setting by the merge's rule; the bookkeeping entries are named.

## Requirement Clarity

- [x] CHK004 - Is the equality of release velocities 0 and 64 stated? [Clarity, Spec §FR-002] — Met: FR-002: 0 counts as 64.
- [x] CHK005 - Is "agree with what a merge takes" stated as a countable rule? [Clarity, Spec §Input readings] — Met: Input readings and contracts: notes taken = added + removed + changed + moved + 2 x renumbered; each chord, section, setting taken or left out.

## Requirement Consistency

- [x] CHK006 - Are the reasons named for left-out chords, sections and settings consistent with the existing merge report reasons? [Consistency, Spec §FR-004, §FR-005] — Met: outside_scope and both_changed are existing MergeLeftOut reasons (selective_merge.h).
- [x] CHK007 - Does "identical versions give an empty diff" stay consistent with a diff that has only renumbered notes? [Consistency, Spec §FR-006] — Met: FR-006 now says a renumbered-only diff is not empty and lists them.

## Acceptance Criteria Quality

- [x] CHK008 - Are SC-001 and SC-002 given as exact counts on one planted pair? [Measurability] — Met: SC-001 and SC-002 give exact counts on the planted pair.

## Scenario and Dependency Coverage

- [x] CHK009 - Are the bar-range and track-scoped merge cases covered (taken or outside_scope)? [Coverage, Spec §Story 3, §Edge Cases] — Met: Story 3 scenario 3 (bar range takes the chord) and Edge Cases (track or bar scope: outside_scope).
- [x] CHK010 - Are the dependencies on another agent's file and on MG-3955 stated? [Dependency, Spec §Assumptions] — Met: Assumptions name merge_action.cpp:150 and MG-3955.
