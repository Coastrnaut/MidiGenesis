# Requirements Quality Checklist: MG-425 Scale and chord guides

**Purpose**: Reviewer audit of the MG-425 requirements (variable harmony, colour-independent markings, disable option, read-only behaviour, regressions, keyboard access, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean implementation is complete. Items are left unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Are scale regions defined for the initial key and every key change, including how a change at a bar maps to time? [Completeness, Spec §FR-001, data-model]
- [x] CHK002 - Are chord regions defined including overlaps, zero-length chords and chords without stored pitch classes? [Completeness, Spec §FR-002, Edge Cases]
- [x] CHK003 - Are labels for key and chord regions specified? [Completeness, Spec §FR-002, FR-003]
- [x] CHK004 - Is the accessible description's reference position and wording specified? [Completeness, Spec §FR-007, US4]

## Requirement Clarity

- [x] CHK005 - Is each marking's non-colour cue (dotted, diagonal, thick outline, text) named? [Clarity, Spec §FR-006, plan]
- [x] CHK006 - Is the initial on/off state and the toggle keys unambiguous? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK007 - Is the drawing order of guides relative to rows, grid lines and notes specified? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK008 - Is the disable option consistent with "identical output when off"? [Consistency, Spec §FR-004, SC-002]
- [x] CHK009 - Are guide colour cues consistent with the MG-410 palette rule that no state is colour-only? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK010 - Is the variable-harmony criterion measurable against an independent per-column reference with a stated sample size? [Measurability, Spec §SC-001, Clarifications]
- [x] CHK011 - Is "colour-independent" measurable as a property of every guide mark? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are unknown scales, chords beyond the song end and off-screen regions covered? [Coverage, Edge Cases, NFR-002]

## Non-Functional Requirements

- [x] CHK013 - Is it explicit that guides never change notes, selection or the song? [Read-only, Spec §FR-005]
- [x] CHK014 - Is drawing work bounded by the visible area? [Performance, Spec §NFR-002]
- [x] CHK015 - Is the absence of network access and persistence stated? [Offline/Privacy, Spec §NFR-003]
- [x] CHK016 - Are keyboard toggles and the accessible text specified? [Accessibility, Spec §FR-004, FR-007]
- [x] CHK017 - Is preservation of existing pixel/scene fixtures required? [Regression, Clarifications, quickstart]
- [x] CHK018 - Is human control explicit (guides are display aids; nothing is applied to notes)? [Human control, Data ownership]

## Dependencies and Assumptions

- [x] CHK019 - Are dependencies on the theory scale table, the song's key/chord model and sources S618/S619 documented? [Dependency, Assumptions, plan]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; cancel-restores-exactly drags, explicit paste mapping, bounded velocity, reserved-controller checks and colour-independent guides cross-checked against tests.
