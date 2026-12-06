# GUI Requirements Quality Checklist: Metric validity surfaces

**Purpose**: Merge-gate review of GUI/accessibility requirement quality for MG-730 (R6-199)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. `/speckit-implement` reads these markers and does not change them.

## Accessibility

- [x] CHK001 Is a keyboard path to the card text specified (no mouse hover needed)? [Accessibility, Spec §FR-006, US3-2]
- [x] CHK002 Is the screen-reader exposure of the card text (accessible description) specified? [Accessibility, Spec §FR-006]
- [x] CHK003 Is a non-colour cue required and colour-only cues excluded? [Accessibility, Spec §Clarifications Q1]
- [x] CHK004 Is the placement of the card text relative to the existing tooltip text specified (first line)? [Clarity, Spec §US3-1]

## Scope and Consistency

- [x] CHK005 Is the GUI change limited to the existing evaluation view with no new widget? [Scope, Spec §FR-006]
- [x] CHK006 Is the status-line behaviour when focus leaves or the table is refilled defined or explicitly left as is? [Coverage, Gap]
- [x] CHK007 Is the GUI test environment (offscreen, timeout) stated? [Constraints, Plan §Technical Context]

## Notes

- Generated unticked; evaluated in step S4.1.
