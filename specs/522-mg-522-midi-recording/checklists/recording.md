# Recording Requirements Quality Checklist: MG-522 MIDI recording

**Purpose**: Reviewer audit of requirement quality for MIDI recording, covering explicit arming, exact undo, the lock invariant, one version per take, and evidence
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied. It does not mean the implementation is complete. Items are generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 Are both preconditions for recording (an armed track and a connected input) stated, along with the refusal text for each? [Completeness, Spec §FR-001, Edge Cases]
- [x] CHK002 Are the arm refusals (missing track, locked track) and their codes specified? [Completeness, Spec §FR-002]
- [x] CHK003 Is the conversion from timestamp to song position defined, including the take start position and the tempo map? [Completeness, Spec §FR-003, Assumptions]
- [x] CHK004 Are all three review outcomes (Keep, Keep quantized, Discard) and their effects on the song specified? [Completeness, Spec §FR-006, §FR-009]

## Requirement Clarity

- [x] CHK005 Is "undo exact" defined measurably, as a byte-identical serialization after undo? [Clarity, Spec §FR-007, §SC-002]
- [x] CHK006 Are the quantize grid choices, the strength range, and the defaults stated? [Clarity, Spec US2, Clarifications]
- [x] CHK007 Is "one version per take" stated for both legacy mode and song workspace mode? [Clarity, Spec §FR-006, US2]
- [x] CHK008 Is "no overwrite of locked material" defined beyond the track lock, covering locked notes on the target track and every other track? [Clarity, Spec §FR-008, US3]

## Requirement Consistency

- [x] CHK009 Are the arm-time and keep-time lock checks consistent, so that a track locked after arming is refused at both start and keep? [Consistency, Spec US3]
- [x] CHK010 Is the additive (overdub) scope consistent with the out-of-scope statement on replacing regions? [Consistency, Assumptions]

## Acceptance Criteria Quality

- [x] CHK011 Is the timing tolerance quantified (within 1 tick)? [Measurability, Spec §SC-004]
- [x] CHK012 Do the quantize oracle values in US2 follow arithmetically from the stated rule? [Measurability, Spec US2]

## Scenario and Edge Case Coverage

- [x] CHK013 Is losing the input while recording covered, including what happens to the notes already captured? [Exception, Spec §FR-010]
- [x] CHK014 Are an empty take, a deleted armed track, a song changed while a take is pending, and a note-off without a matching note-on all addressed? [Edge Case, Spec Edge Cases]
- [x] CHK015 Is starting a second take while one is pending addressed? [Edge Case, Spec Edge Cases]
- [x] CHK016 Is disarming while recording addressed? [Edge Case, Spec Edge Cases]

## Non-Functional Requirements

- [x] CHK017 Is it stated that arm state, pending takes and quantize settings are not persisted, so only kept notes are durable? [Durability, Spec §FR-012]
- [x] CHK018 Are keyboard access for Arm and Record, and focus that does not move on status changes, required? [Accessibility, Spec §FR-011]
- [x] CHK019 Is it stated who authors a recorded version in the workspace? [Provenance, Clarifications]
- [x] CHK020 Is the absence of network use and of external transmission of recorded notes addressed? [Privacy, Gap]

## Dependencies and Assumptions

- [x] CHK021 Is the dependency on MG-521's input clock and its mock documented, with real-device recording marked as owner-pending? [Assumption, Spec Assumptions, Clarifications]
- [x] CHK022 Are the metronome, recording during playback, and controller capture explicitly excluded? [Assumption, Spec Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Agent note: CHK020 was a gap. Recording is local. Notes move from the MG-521 input into the document only, and nothing is sent anywhere. A sentence was added to FR-012. The boxes remain unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; user-chosen device opening, single-step recording, safe reset on every stop path, byte-identical guided export and non-focus-stealing status cross-checked against mock-device tests.
