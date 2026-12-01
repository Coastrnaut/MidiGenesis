# Requirements Quality Checklist: MG-422 Copy paste duplicate

**Purpose**: Reviewer audit of the MG-422 requirements (relative timing, unique IDs, exact undo, mapping, locks, regressions, keyboard access, durability, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean implementation is complete. Items are left unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 - Are all copied note attributes (offset, length, pitch, velocity, articulation, source track) enumerated? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the paste position formula (bar start + in-bar offset + note offset) fully specified, including variable meters? [Completeness, Spec §FR-002, US1/AC3]
- [ ] CHK003 - Is the duplicate destination (bar after the group's last bar) defined, including how the last bar is computed? [Completeness, Spec §FR-003]
- [ ] CHK004 - Are all mapping modes and the refusal for unmapped or unavailable targets specified? [Completeness, Spec §FR-005]
- [ ] CHK005 - Is the selection after a paste defined? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK006 - Is "unique ID" defined relative to the whole song before the paste and within the pasted set? [Clarity, Spec §SC-002]
- [ ] CHK007 - Is the keyboard paste destination (pointer bar vs next bar) unambiguous? [Clarity, Clarifications]
- [ ] CHK008 - Are error codes named for empty selection, empty clipboard, unmapped track and out-of-range pastes? [Clarity, Error states]

## Requirement Consistency

- [ ] CHK009 - Is the paste edit consistent with the existing creation edit (one undo step, IDs at apply, lock re-check)? [Consistency, Spec §FR-004, FR-006]
- [ ] CHK010 - Are Ctrl+C/V/Shift+V/D free of conflicts with existing roll keys (Ctrl+A, Ctrl+arrows, Ctrl+Enter)? [Consistency, Spec §FR-008]
- [ ] CHK011 - Is multi-track confirmation (MG-414) consistent with pastes that touch several tracks? [Consistency, Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK012 - Are randomized sample sizes and 100%/0 thresholds stated for timing, IDs, undo and target tracks? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK013 - Is "undo exact" measurable as byte-identical song serialization? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK014 - Are edits to the source after copying (snapshot semantics) and a deleted source track covered? [Coverage, Edge Cases]
- [ ] CHK015 - Are pastes past the end of the tick domain and overlapping existing notes covered? [Coverage, Edge Cases]

## Non-Functional Requirements

- [ ] CHK016 - Is it explicit that the clipboard is not persisted and the system clipboard is not used? [Privacy, Spec §NFR-002, Clarifications]
- [ ] CHK017 - Is the edit sink the only write path (one undo step / one workspace version)? [Durability, Spec §FR-004]
- [ ] CHK018 - Is no network access required or allowed? [Offline, Spec §NFR-002]
- [ ] CHK019 - Are accessible text and keyboard equivalents specified for copy, paste and duplicate? [Accessibility, Spec §FR-008]
- [ ] CHK020 - Is preservation of prior roll behaviour stated with regression coverage? [Regression, Spec §NFR-003]
- [ ] CHK021 - Is human control explicit (pastes only on the musician's command, never automatic)? [Human control, Data ownership]

## Dependencies and Assumptions

- [ ] CHK022 - Are dependencies on MG-420 creation, MG-414 scopes and the research sources (S612, S613) documented? [Dependency, Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
