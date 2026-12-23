# Requirements Quality Checklist: Branch diff counts right (MG-4161)

**Purpose**: Unit tests for the requirements of the diff and merge agreement fixes
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is "equal content" defined field by field for the pairing of renumbered notes? [Completeness, Spec §Input readings]
- [ ] CHK002 - Is the order of pairing defined when several equal notes share one place? [Edge Case, Spec §Edge Cases]
- [ ] CHK003 - Are the setting names that count listed, and the entries that do not count named? [Completeness, Spec §FR-003, Clarifications]

## Requirement Clarity

- [ ] CHK004 - Is the equality of release velocities 0 and 64 stated? [Clarity, Spec §FR-002]
- [ ] CHK005 - Is "agree with what a merge takes" stated as a countable rule? [Clarity, Spec §Input readings]

## Requirement Consistency

- [ ] CHK006 - Are the reasons named for left-out chords, sections and settings consistent with the existing merge report reasons? [Consistency, Spec §FR-004, §FR-005]
- [ ] CHK007 - Does "identical versions give an empty diff" stay consistent with a diff that has only renumbered notes? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [ ] CHK008 - Are SC-001 and SC-002 given as exact counts on one planted pair? [Measurability]

## Scenario and Dependency Coverage

- [ ] CHK009 - Are the bar-range and track-scoped merge cases covered (taken or outside_scope)? [Coverage, Spec §Story 3, §Edge Cases]
- [ ] CHK010 - Are the dependencies on another agent's file and on MG-3955 stated? [Dependency, Spec §Assumptions]
