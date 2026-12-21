# Interaction Requirements Checklist: Piano roll findings and note menu from the keyboard

**Purpose**: Unit tests for the keyboard interaction, accessibility and refusal requirements of MG-1565
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the rule that picks each voice's note at the finding's tick fully specified, including ties? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all refusal cases of the pair mapping listed with a code and a message content? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the actions in the note context menu enumerated and tied to existing shortcuts? [Completeness, Spec §FR-005]
- [x] CHK004 - Is the source of the listed findings (which checker reading, when it runs) defined? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK005 - Is "at the note" defined as a measurable position for the menu? [Clarity, Spec §FR-004]
- [x] CHK006 - Is "the first note of the pair" defined unambiguously? [Clarity, Spec §FR-003]
- [x] CHK007 - Is the wording of a findings row specified? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK008 - Are Shift+F10 and the Menu key required to behave the same? [Consistency, Spec §FR-004, Edge Cases]
- [x] CHK009 - Is "selecting is not an edit" consistent between FR-008 and the hidden/out-of-scope edge case? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [x] CHK010 - Can SC-001 be checked objectively (exact count of notes and tracks)? [Measurability, Spec §SC-001]
- [x] CHK011 - Does SC-002 state both the focus and the cursor-note condition after close? [Measurability, Spec §SC-002]

## Scenario Coverage

- [x] CHK012 - Are requirements defined for closing the menu by choosing an action as well as by Escape? [Coverage, Spec §FR-006]
- [x] CHK013 - Is the no-note-under-cursor case covered with an observable outcome? [Coverage, Spec §FR-007]
- [x] CHK014 - Is the stale finding (song changed) case covered? [Coverage, Spec §FR-009]

## Edge Case Coverage

- [x] CHK015 - Is the menu position defined when the cursor note is scrolled out of view? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is the behaviour defined when the chosen action deletes the cursor note? [Edge Case, Spec §FR-006]

## Non-Functional Requirements

- [x] CHK017 - Are screen-reader announcements specified for the selection made by Enter on a finding? [Accessibility, Gap]
- [x] CHK018 - Is the findings list required to be reachable by keyboard (focus order)? [Accessibility, Spec §FR-003]

## Dependencies & Assumptions

- [x] CHK019 - Is the dependency on the located voice-leading checkers stated with its finding fields? [Dependency, Spec §Assumptions]
