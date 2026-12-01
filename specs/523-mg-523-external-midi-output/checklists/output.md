# Output Requirements Quality Checklist: MG-523 External MIDI output

**Purpose**: Reviewer audit of the requirement quality for external MIDI output. Scope: the safe reset on every stop path, mock timing kept apart from actual-device validation, a single sound source, device loss, keyboard access, and no change to the song.
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the implementation is complete. Items are generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 Are all stop paths that require the safe reset listed (Stop, Panic, end of song, device change, close, restart)? [Completeness, Spec §FR-004]
- [x] CHK002 Is the content and order of the safe reset specified: which controllers, how many channels, and where the native reset falls? [Completeness, Spec US3, Clarifications]
- [x] CHK003 Are the messages that are sent (program, controls, notes) and the ones that are excluded (clock, song position, system exclusive) stated? [Completeness, Clarifications, Assumptions]
- [x] CHK004 Are the device states and their status texts listed for output, as they are for input? [Completeness, Spec Key Entities]

## Requirement Clarity

- [x] CHK005 Is the bound on lateness quantified (one 2 ms timer interval on an exact clock), and is "no earlier than due" stated? [Clarity, Spec §FR-003, §SC-001]
- [x] CHK006 Is the order of a note-off and a note-on at the same time defined? [Clarity, Spec §FR-002]
- [x] CHK007 Is "mute and solo respected" consistent with how the renderer treats mute and solo? Does the spec say whether preview-only trims apply? [Clarity, Assumptions]

## Requirement Consistency

- [x] CHK008 Does the single-sound-source rule hold in both directions (in-app Play stops external playback, and Play external stops the in-app preview)? [Consistency, Spec §FR-007, Edge Cases]
- [x] CHK009 Are the rules for explicit choice, remembered device and device loss consistent with MG-521 input? [Consistency, Spec §FR-001, §FR-006]

## Acceptance Criteria Quality

- [x] CHK010 Can SC-001 and SC-002 be measured with a mock port and a mock clock, without hardware? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK011 Is the number of reset messages (64 plus note-offs) stated so that it can be checked? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK012 Are the cases "no output chosen" and "nothing to play" given refusal texts? [Edge Case, Spec Edge Cases]
- [x] CHK013 Is restarting while playing covered, with a reset before the new playback? [Edge Case, Spec Edge Cases]
- [x] CHK014 Is the behaviour when the song is edited during playback defined? [Edge Case, Spec Edge Cases]
- [x] CHK015 Is the behaviour when a device is lost mid-playback specified, including whether a reset is attempted on a lost device? [Exception, Spec US4, §FR-006]

## Non-Functional Requirements

- [x] CHK016 Is it explicit that actual-device timing and audible results are owner-pending and never claimed? [Evidence, Spec §FR-009, Assumptions]
- [x] CHK017 Are keyboard access and accessible names required for the new commands and the dialog controls? [Accessibility, Spec §FR-010]
- [x] CHK018 Is the absence of network use stated, along with the fact that nothing is persisted except the device preselection? [Privacy, Gap]

## Dependencies and Assumptions

- [x] CHK019 Is the timer-resolution limitation on real devices documented? [Assumption, Spec Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Agent note on CHK018 (gap): output stays local through the platform MIDI interface, and only `midi/outputDevice` is stored per user. A sentence saying so was added to FR-008. The boxes remain unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; user-chosen device opening, single-step recording, safe reset on every stop path, byte-identical guided export and non-focus-stealing status cross-checked against mock-device tests.
