# Requirements Quality Checklist: MG-422 Copy paste duplicate

**Purpose**: Reviewer audit of the MG-422 requirements (relative timing, unique IDs, exact undo, mapping, locks, regressions, keyboard access, durability, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean implementation is complete. Items are left unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Are all copied note attributes (offset, length, pitch, velocity, articulation, source track) enumerated? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the paste position formula (bar start + in-bar offset + note offset) fully specified, including variable meters? [Completeness, Spec §FR-002, US1/AC3]
- [x] CHK003 - Is the duplicate destination (bar after the group's last bar) defined, including how the last bar is computed? [Completeness, Spec §FR-003]
- [x] CHK004 - Are all mapping modes and the refusal for unmapped or unavailable targets specified? [Completeness, Spec §FR-005]
- [x] CHK005 - Is the selection after a paste defined? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK006 - Is "unique ID" defined relative to the whole song before the paste and within the pasted set? [Clarity, Spec §SC-002]
- [x] CHK007 - Is the keyboard paste destination (pointer bar vs next bar) unambiguous? [Clarity, Clarifications]
- [x] CHK008 - Are error codes named for empty selection, empty clipboard, unmapped track and out-of-range pastes? [Clarity, Error states]

## Requirement Consistency

- [x] CHK009 - Is the paste edit consistent with the existing creation edit (one undo step, IDs at apply, lock re-check)? [Consistency, Spec §FR-004, FR-006]
- [x] CHK010 - Are Ctrl+C/V/Shift+V/D free of conflicts with existing roll keys (Ctrl+A, Ctrl+arrows, Ctrl+Enter)? [Consistency, Spec §FR-008]
- [x] CHK011 - Is multi-track confirmation (MG-414) consistent with pastes that touch several tracks? [Consistency, Edge Cases]

## Acceptance Criteria Quality

- [x] CHK012 - Are randomized sample sizes and 100%/0 thresholds stated for timing, IDs, undo and target tracks? [Measurability, Spec §SC-001..SC-004]
- [x] CHK013 - Is "undo exact" measurable as byte-identical song serialization? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are edits to the source after copying (snapshot semantics) and a deleted source track covered? [Coverage, Edge Cases]
- [x] CHK015 - Are pastes past the end of the tick domain and overlapping existing notes covered? [Coverage, Edge Cases]

## Non-Functional Requirements

- [x] CHK016 - Is it explicit that the clipboard is not persisted and the system clipboard is not used? [Privacy, Spec §NFR-002, Clarifications]
- [x] CHK017 - Is the edit sink the only write path (one undo step / one workspace version)? [Durability, Spec §FR-004]
- [x] CHK018 - Is no network access required or allowed? [Offline, Spec §NFR-002]
- [x] CHK019 - Are accessible text and keyboard equivalents specified for copy, paste and duplicate? [Accessibility, Spec §FR-008]
- [x] CHK020 - Is preservation of prior roll behaviour stated with regression coverage? [Regression, Spec §NFR-003]
- [x] CHK021 - Is human control explicit (pastes only on the musician's command, never automatic)? [Human control, Data ownership]

## Dependencies and Assumptions

- [x] CHK022 - Are dependencies on MG-420 creation, MG-414 scopes and the research sources (S612, S613) documented? [Dependency, Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; cancel-restores-exactly drags, explicit paste mapping, bounded velocity, reserved-controller checks and colour-independent guides cross-checked against tests.
