# Mixer Requirements Quality Checklist: MG-516 Track mixer

**Purpose**: Reviewer-owned audit of the quality of the requirements for the solo/mute rule, MIDI versus preview meaning, undo, export and accessibility
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged that a requirements-quality criterion is satisfied. It does not mean the implementation is complete. Items are generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 Is the audible rule stated completely, including multi-solo and mute over solo? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 Is the export meaning of every control stated (standard MIDI export, production export option, project file)? [Completeness, Spec §US2, Data model]
- [x] CHK003 Are the preview-only values' lifetime and reset defined? [Completeness, Clarifications]

## Requirement Clarity

- [x] CHK004 Is the representation of MIDI volume and pan (CC7/CC10 at the track start, "not set" semantics) unambiguous? [Clarity, Spec §FR-003]
- [x] CHK005 Is the preview trim's effect (a velocity approximation) explained so that users are not misled? [Clarity, Clarifications]
- [x] CHK006 Is it stated that the original oscillator does not interpret CC7/CC10? [Clarity, Spec §US3]

## Requirement Consistency

- [x] CHK007 Is the mixer's rule consistent with the existing render rule and with the older track panel's mute/solo boxes? [Consistency, Clarifications]
- [x] CHK008 Are lock rules consistent with the browser (content refused, monitoring allowed)? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK009 Are SC-001 (64 combinations, render identity) and SC-002 (0 export or project differences from preview values) measurable? [Measurability]
- [x] CHK010 Is "one undo step per song edit, none per preview edit" objectively measurable? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK011 Are a locked track, removing a controller, an empty track, a deleted track's preview values and an all-preview-muted Play covered? [Coverage, Spec §Edge Cases]
- [x] CHK012 Is the effect of mixer changes on already rendered audio specified? [Coverage, Spec §FR-006]

## Non-Functional

- [x] CHK013 Are accessible names and non-colour state text required for every control? [Accessibility, Spec §FR-005, FR-008]
- [x] CHK014 Is the no-change guarantee for existing render outputs stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but never changes the markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; single transport ownership, exact tempo map fixture, visible fallback, undoable program change and export-vs-preview mixer semantics cross-checked against tests.
