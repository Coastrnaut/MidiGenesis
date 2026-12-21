# Undo and Navigation Checklist: MG-3061

**Purpose**: Unit tests for the requirements of Undo after an active-track switch
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are the song state and the active-track state after Undo both specified? [Completeness, Spec §FR-001, FR-002]
- [x] CHK002 Is Redo after the Undo given an expected song and active track? [Completeness, Spec §FR-003]
- [x] CHK003 Are all three places that show the active track (layer model, drawing track, edit scope) named? [Completeness, Spec §FR-002, SC-001]

## Requirement Clarity

- [x] CHK004 Is "the next track" defined, including how a hidden track is skipped? [Clarity, Spec §Edge Cases]
- [x] CHK005 Is "undone" defined as an exact comparison with the song before the edit? [Clarity, Spec §FR-001]

## Requirement Consistency

- [x] CHK006 Do the spec, the contract table and the data-model oracle rule agree on every step's song and active track? [Consistency, Contract]
- [x] CHK007 Is it consistent that the active track is view state (no undo step) throughout spec and plan? [Consistency, Spec §Key Entities]

## Acceptance Criteria Quality

- [x] CHK008 Are both planted runs described precisely enough to be built from one real observation? [Measurability, Spec §FR-004, SC-002]

## Keyboard and Accessibility

- [x] CHK009 Are the keyboard routes for switching, Undo and Redo named, with no new shortcut introduced? [Coverage, Spec §FR-005, Contract]

## Dependencies & Assumptions

- [x] CHK010 Is the assumption that the menu Undo calls the same document Undo stated with where it is already covered? [Assumption, Spec §Clarifications]

## Notes

- Review 2026-12-21: 10 of 10 met against spec, plan, data model and contract; no spec change needed.

- `/speckit-implement` reads checklist state but does not change markers.
