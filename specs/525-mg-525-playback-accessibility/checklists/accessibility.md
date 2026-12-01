# Accessibility Requirements Quality Checklist: MG-525 Playback accessibility

**Purpose**: Reviewer audit of the requirement quality for keyboard transport, screen-reader status, focus stability and announcement throttling
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied. It does not mean the implementation is complete. Items are generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 Are all keyboard transport commands listed with their keys and access keys? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 Are the status fields (state, position, total, track) and the exact text format specified? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK003 Is the status for an empty song and for a non-song transport owner defined? [Completeness, Spec Edge Cases]

## Requirement Clarity

- [x] CHK004 Is "no moving focus" defined measurably, as the focused widget being unchanged across updates? [Clarity, Spec §FR-004, §SC-001]
- [x] CHK005 Is the announcement throttle quantified (refresh interval, minimum interval, immediate on state change)? [Clarity, Spec §FR-005, Clarifications]
- [x] CHK006 Is the bar-step behaviour at the song boundaries (first and last bar) specified? [Clarity, Spec §FR-002, US1]

## Requirement Consistency

- [x] CHK007 Are the new keys consistent with the MG-527 conventions (reserved keys, keys that text fields keep)? [Consistency, Assumptions, Clarifications]
- [x] CHK008 Is the status label's naming consistent with the MG-529 label policy (text as name, caption as description)? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [x] CHK009 Can the announcement bound (seconds + state changes + 1) be measured without a running screen reader? [Measurability, Spec §SC-002]
- [x] CHK010 Is "status matches the position to the beat" objectively checkable after each command? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK011 Is a bar step on a song that is not loaded covered, including the guarantee that nothing sounds? [Edge Case, Spec US1, Clarifications]
- [x] CHK012 Is playing-while-stepping covered (playback continues)? [Scenario, Spec US1]
- [x] CHK013 Are focus locations other than the track list (piano roll, keyboard strip, dialogs) covered? [Coverage, Spec US3]

## Non-Functional Requirements

- [x] CHK014 Is it explicit that no claim is made about real screen-reader speech, and that listening is owner-pending? [Evidence, Assumptions]
- [x] CHK015 Is it stated that these commands never change the song or its history? [Integrity, Spec §FR-007]
- [x] CHK016 Are refresh cost and timer behaviour while idle addressed? [Performance, Gap]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Agent note on CHK016: this was a gap. The 250 ms refresh only recomputes a short string and announces nothing unless the text changes, so an idle refresh costs nothing audible. A sentence saying so was added to FR-005. Boxes remain unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; user-chosen device opening, single-step recording, safe reset on every stop path, byte-identical guided export and non-focus-stealing status cross-checked against mock-device tests.
