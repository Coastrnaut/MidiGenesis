# Requirements Quality Checklist: MG-421 Move and resize

**Purpose**: Reviewer audit of the MG-421 requirements (cancellation, locks, non-positive length, regressions, keyboard access, durability, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean implementation is complete. Items are left unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Are all cancellation triggers (Escape, focus loss, scope change, tool change, song change) enumerated? [Completeness, Spec §FR-006]
- [x] CHK002 - Is the restored state after cancellation defined for both the song and the selection? [Completeness, Spec §FR-006, US3]
- [x] CHK003 - Are refusal points defined both at press (locked/context notes) and at apply (lock races)? [Completeness, Spec §FR-007]
- [x] CHK004 - Is the minimum resulting length defined for end and start resizes, with and without snapping? [Completeness, Spec §FR-008, Edge Cases]
- [x] CHK005 - Are keyboard equivalents specified for both edges and both directions? [Completeness, Spec §FR-009]
- [x] CHK006 - Is the preview content (target rectangles, status text with operation, count and amounts) specified? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK007 - Is the constrained-axis choice rule (larger pixel displacement, ties to time, re-evaluated per move) unambiguous? [Clarity, Spec §FR-001, Clarifications]
- [x] CHK008 - Are handle sizes and the 8 px threshold stated precisely, including the narrow-note fallback? [Clarity, Spec §FR-002]
- [x] CHK009 - Is the new error code for non-positive length named and distinguished from the generic range code? [Clarity, Spec §FR-008, Error states]
- [x] CHK010 - Is "one edit per gesture" defined for no-op drags (release at the start point)? [Clarity, Spec §FR-005, Edge Cases]

## Requirement Consistency

- [x] CHK011 - Does the Shift constraint modifier avoid conflicting with Shift-at-press (add to selection, MG-419)? [Consistency, Assumptions]
- [x] CHK012 - Do the keyboard edge keys avoid conflicts with existing nudge (arrows, Shift+arrows) and selection keys (Ctrl+arrows)? [Consistency, Spec §FR-009, Assumptions]
- [x] CHK013 - Are multi-track scope confirmation rules (MG-414) consistent with resize-start edits? [Consistency, Edge Cases]

## Acceptance Criteria Quality

- [x] CHK014 - Are the randomized sample sizes (>= 2,000) and pass thresholds (100%/0) stated for each acceptance property? [Measurability, Spec §SC-001..SC-003]
- [x] CHK015 - Is "restores original" measurable as byte-identical song serialization and equal selection? [Measurability, Spec §SC-001]
- [x] CHK016 - Is undo exactness measurable (byte-identical restore)? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK017 - Are boundary cases (tick 0, pitch 0/127, end of tick domain) covered for moves and both resizes? [Coverage, Edge Cases]
- [x] CHK018 - Is the behaviour defined when selected notes have different lengths and the shortest reaches the minimum? [Coverage, Edge Cases]
- [x] CHK019 - Are overlapping-note presses (pick list, no drag) covered? [Coverage, Edge Cases]

## Non-Functional Requirements

- [x] CHK020 - Is it explicit that drag state is never persisted and no write happens per pointer event? [Durability, Spec §NFR-002, Data ownership]
- [x] CHK021 - Is the durable path (edit sink -> one undo step / one workspace version) specified as the only write path? [Durability, Spec §FR-005, Clarifications]
- [x] CHK022 - Is the absence of network access and new persistence stated? [Privacy, Spec §NFR-002]
- [x] CHK023 - Are accessibility requirements (status/accessible text during drags, keyboard equivalents, non-colour cues) specified? [Accessibility, Spec §FR-004, FR-009]
- [x] CHK024 - Is preservation of prior move/resize/snap/selection/draw behaviour stated as a requirement with regression coverage? [Regression, Spec §NFR-003]
- [x] CHK025 - Is Qt-free placement of gesture, hit-test and validation logic required? [Architecture, Spec §NFR-001]

## Dependencies and Assumptions

- [x] CHK026 - Are dependencies on MG-413..MG-420 behaviour and the research sources (S610, S611) documented? [Dependency, Assumptions]
- [x] CHK027 - Is it stated that human control is preserved (musician-initiated gestures only, no automatic edits)? [Human control, Gap]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; cancel-restores-exactly drags, explicit paste mapping, bounded velocity, reserved-controller checks and colour-independent guides cross-checked against tests.
