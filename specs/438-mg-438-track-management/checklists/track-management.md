# Track Management Requirements Quality Checklist: MG-438 Track management

**Purpose**: Reviewer-owned audit of the MG-438 requirements: stable identities, confirmation of destructive operations, exact undo, lock and revision invariants, durability, human control, privacy, keyboard access and evidence.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation is done.
These items were generated unchecked because checkbox state belongs to the lead reviewer. `/speckit-implement` reads these markers and never edits them.
No interactive answers were given, so defaults were used: standard depth, a PR reviewer as audience, and a focus on identity, confirmation and undo.

## Requirement Completeness

- [x] CHK001 - Are all seven operation kinds (rename, reorder, add, remove, colour, instrument, group) specified with inputs and limits? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the content of the removal confirmation (track name, notes, controller events) fully specified? [Completeness, Spec §FR-004]
- [x] CHK003 - Is the channel assignment for new tracks specified, including drums and the all-channels-used case? [Completeness, Clarifications]
- [x] CHK004 - Is persistence of groups across save and load specified? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 - Is "stable identity" defined, including that removed identities are never reissued? [Clarity, Spec §FR-002]
- [x] CHK006 - Are the name and group validity rules (length, control characters, trimming) explicit? [Clarity, Spec §Edge Cases]
- [x] CHK007 - Is it unambiguous which operations a lock blocks and which it allows? [Clarity, Spec §FR-005, Clarifications]

## Requirement Consistency

- [x] CHK008 - Is the colour ownership decision consistent with the MG-409/MG-410 layer model and with "undo exact" (colour excluded from song undo)? [Consistency, Spec §FR-006]
- [x] CHK009 - Is song track order clearly distinguished from the layer model's display order? [Consistency, Spec §Assumptions]
- [x] CHK010 - Is the confirmation's staleness rule consistent with the stale-preview rule of MG-437? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [x] CHK011 - Can "undo exact" be measured as zero differences of the whole song? [Measurability, Spec §SC-002]
- [x] CHK012 - Can byte-identity of existing saved songs be measured on fixtures? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are cancel, stale confirmation and wrong-track confirmation flows covered? [Coverage, Spec §User Story 2]
- [x] CHK014 - Is removal of the last track covered? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the low-contrast colour refusal covered with a user-visible reason? [Edge Case, Spec §User Story 4]
- [x] CHK016 - Are moves to the same position and beyond the end defined? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK017 - Are no-network and no-GUI requirements stated for the operations? [Non-Functional, Spec §FR-008]
- [x] CHK018 - Are keyboard access, accessible names and the dialog's safe default specified? [Accessibility, Spec §FR-009]
- [x] CHK019 - Is it stated that track management touches no provider or personal data? [Privacy, Gap]

## Dependencies and Assumptions

- [x] CHK020 - Are the MG-327 workspace seam and the MG-437 dependency documented? [Dependency, Spec §Dependency]
- [x] CHK021 - Are non-goals (routing, nested groups, drag-and-drop, docking) explicit? [Scope, Spec §Assumptions]

## Notes

- Items left unchecked for the lead's review (worktree agent rule).
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; preview-then-commit section edits, two-step track removal, version-checked chord references, read-only motif relations and target-only energy edits cross-checked against tests.
