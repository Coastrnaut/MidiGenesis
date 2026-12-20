# Edit History Requirements Checklist: Passage and track undo

**Purpose**: Unit tests for the scope, conflict, no-silent-loss and keyboard requirements of MG-1576
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the scope (tracks, optional bar range) fully defined, including how a note belongs to the range? [Completeness, Spec §FR-001, FR-008]
- [x] CHK002 - Are the three kinds of note change (created, deleted, edited) and how each is reverted specified? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the track settings restored by a whole-track undo listed? [Completeness, Spec §FR-003]
- [x] CHK004 - Is the label of the resulting undo step specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 - Is "a later change touched the same notes" defined measurably? [Clarity, Spec §FR-004]
- [x] CHK006 - Is "overlap" defined (track, pitch, time)? [Clarity, Spec §FR-005]
- [x] CHK007 - Is the conflict message content defined (track, bar, pitch)? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK008 - Do the keyboard requirement and the clarification about the bar selection agree? [Consistency, Spec §FR-007, Clarifications]

## Acceptance Criteria Quality

- [x] CHK009 - Are SC-001..SC-004 objectively checkable? [Measurability, Spec §SC]

## Scenario Coverage

- [x] CHK010 - Are both the whole-track and the bar-range cases covered by acceptance scenarios? [Coverage, Spec §Acceptance 1-2]
- [x] CHK011 - Are refusals for nothing in scope, missing track and locks covered? [Coverage, Spec §Edge Cases]

## Edge Case Coverage

- [x] CHK012 - Is the behaviour defined when the history holds no change for the scope? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is the behaviour defined in a shared (workspace-attached) song? [Edge Case, Gap]

## Non-Functional Requirements

- [x] CHK014 - Is the outcome announced for screen readers (status text)? [Accessibility, Spec §FR-007]
- [x] CHK015 - Is "refuse whole, no partial undo" stated? [Safety, Spec §Clarifications]

## Dependencies & Assumptions

- [x] CHK016 - Is the reliance on full song states per history step stated? [Assumption, Spec §Assumptions]
