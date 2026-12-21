# UX Requirements Checklist: Finding audition panel docked (MG-3794)

**Purpose**: requirements quality of docking, keyboard, refresh and stale auditions
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer (the feature agent, asked by the brief) found the requirement well written, not that it is built.

## Requirement Completeness

- [x] CHK001 Are both ways of opening (menu path and key) named exactly? [Completeness, Spec §FR-001]
- [x] CHK002 Are the causes of a new revision listed (edit, undo, redo, other writer, other song)? [Completeness, Spec §US2]
- [x] CHK003 Is the behaviour of a hidden panel specified? [Completeness, Spec §FR-003]
- [x] CHK004 Is the absence of an accept command stated? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK005 Is "still exists" of a finding defined by exact properties? [Clarity, Spec §FR-006]
- [x] CHK006 Is the moment a pair becomes out of date defined? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK007 Do the change notice without a change and FR-004 agree? [Consistency, Spec §Edge Cases, Clarifications]
- [x] CHK008 Is the relation to the Compare A/B consistent between FR-007, FR-008 and the edge cases? [Consistency]

## Acceptance Criteria Quality

- [x] CHK009 Are SC-001 to SC-004 countable and tied to a named test or check? [Measurability]

## Edge Case Coverage

- [x] CHK010 Are songs without import details, reopened projects and empty songs covered? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK011 Are keyboard reference, shortcut help, palette, help text and empty state required? [Accessibility, Spec §FR-009]
- [x] CHK012 Is it stated that nothing is written or sent and no listening is claimed? [Spec §FR-008, Assumptions]
