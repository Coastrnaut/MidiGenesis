# Editing Requirements Checklist: Piano roll paste modes

**Purpose**: Unit tests for the atomicity, undo, lock and keyboard requirements of MG-3777
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the pasted span defined in both tracks and time, with its bounds (half-open)? [Completeness, Spec §FR-002, Key Entities]
- [x] CHK002 - Are the notes removed by replace defined by an exact rule (start inside the span)? [Completeness, Spec §FR-003]
- [x] CHK003 - Are the notes moved by insert and the shift amount defined exactly? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the undo label wording specified for each mode? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK005 - Is "one undo restores the span" stated as a byte-identical restore of the song? [Clarity, Spec §FR-006, SC-004]
- [x] CHK006 - Is the default mode and its lifetime (when it resets) specified? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 - Is merge consistent with the existing paste (no behaviour change for today's users)? [Consistency, Spec §FR-005, Assumptions]
- [x] CHK008 - Is the ownership-by-onset rule consistent between replace and insert edge cases? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK009 - Are SC-001..SC-003 expressed as exact counts or exact shifts? [Measurability, Spec §SC-001..003]

## Scenario Coverage

- [x] CHK010 - Are refusal cases (locked note, locked track, out of range) all-or-nothing and named? [Coverage, Spec §FR-007]
- [x] CHK011 - Are empty-span replace and nothing-after insert defined? [Coverage, Spec §Edge Cases]
- [x] CHK012 - Is redo after undo covered? [Coverage, Spec §FR-006]

## Edge Case Coverage

- [x] CHK013 - Is the effect of insert on tracks without pasted notes, controllers, chords and sections defined? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is behaviour defined when the mode changes and the song changes? [Edge Case, Gap]

## Non-Functional Requirements

- [x] CHK015 - Is the current mode exposed to screen readers, not only drawn? [Accessibility, Spec §FR-008]
- [x] CHK016 - Are keyboard shortcuts for choosing the mode specified without clashing with existing shortcuts? [Accessibility, Spec §FR-008]

## Dependencies & Assumptions

- [x] CHK017 - Is the meter assumption for the span length stated? [Assumption, Spec §Assumptions]
