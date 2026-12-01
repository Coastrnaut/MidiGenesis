# Export Requirements Quality Checklist: MG-524 Export assistant

**Purpose**: Reviewer audit of the requirement quality for the export assistant. Scope: reuse of the production export, an explicit path, overwrite confirmation, no stray writes, audio previews and keyboard access.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied. It does not mean the implementation is complete. Items are generated unchecked for the lead.

## Requirement Completeness

- [ ] CHK001 Are the four exportable items and the exact files each one produces listed? [Completeness, Spec §FR-001, US1]
- [ ] CHK002 Is the destination layout (`<folder>/<name>/` with `stems/` and `audio/`) stated? [Completeness, Spec US3, Clarifications]
- [ ] CHK003 Are the contents and default answer of the overwrite confirmation specified? [Completeness, Spec §FR-004, Clarifications]

## Requirement Clarity

- [ ] CHK004 Is "reuse the existing production export" defined measurably, as byte identity for the same song and name? [Clarity, Spec §FR-003, §SC-001]
- [ ] CHK005 Is it unambiguous which files may be touched, meaning only the planned files and never any others? [Clarity, Spec §FR-005]
- [ ] CHK006 Is the audio format (rate, bit depth, channels) and the per-track solo rendering specified? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK007 Is the assistant's overwrite behaviour reconciled with the production export's never-overwrite rule? [Consistency, Clarifications]
- [ ] CHK008 Do the empty-track and muted-track rules match the production export defaults? [Consistency, Spec Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK009 Can "declined overwrite changes nothing" be measured (bytes unchanged, no new files)? [Measurability, Spec §SC-002]
- [ ] CHK010 Is "plan equals files written" stated as a criterion? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are refusals defined for an empty song, a missing folder and nothing selected? [Edge Case, Spec Edge Cases, US1]
- [ ] CHK012 Is a partial failure (audio fails after the MIDI files are written) addressed, along with what is left on disk? [Exception, Spec Edge Cases, §FR-006]
- [ ] CHK013 Is the case "destination exists but holds none of the planned files" addressed (no prompt)? [Edge Case, Spec Edge Cases]
- [ ] CHK014 Is name sanitisation addressed, with the plan showing the sanitised name? [Edge Case, Spec Edge Cases]

## Non-Functional Requirements

- [ ] CHK015 Are keyboard access, accessible naming and the keyboard-reference entry required? [Accessibility, Spec §FR-009]
- [ ] CHK016 Is it stated that exporting never changes the song or its history? [Integrity, Spec §FR-008]
- [ ] CHK017 Is temporary data (the staging folder) required to be removed on every path? [Durability, Gap]

## Dependencies and Assumptions

- [ ] CHK018 Are the assumptions about articulation maps and lanes (production defaults) and about the existing menu command documented? [Assumption, Spec Assumptions]
- [ ] CHK019 Is the absence of listening claims for the audio previews stated? [Evidence, Spec Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Agent note on CHK017: this was a gap. Staging removal is stated in Clarifications and data-model.md. A sentence was added to FR-006 so it is in the requirements as well. The boxes remain unchecked for the lead.
