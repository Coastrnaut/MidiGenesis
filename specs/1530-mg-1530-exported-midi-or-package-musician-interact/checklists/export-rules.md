# Export and Melody Rules Checklist: MG-1530

**Purpose**: Unit tests for the requirements of MG-1530 (melody ending rule, export plan, loss preview, loss summary, byte identity)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation.

## Requirement Completeness

- [ ] CHK001 - Is "melody" defined as a concrete set of tracks for the ending rule? [Completeness, Spec §Assumptions]
- [ ] CHK002 - Is the chord used for "chord tone" defined when no chord sounds at the note's start, and when the song has no chords? [Completeness, Spec §Edge Cases]
- [ ] CHK003 - Are both places the mode is saved (compose request and song) named with their exact keys? [Completeness, Spec §FR-003]
- [ ] CHK004 - Is every kind of "default" the preview can list enumerated? [Completeness, Spec §FR-005]
- [ ] CHK005 - Is it stated which export choices change the missing-controllers list? [Completeness, Spec §FR-005]
- [ ] CHK006 - Is the exact wording of the CLI summary line specified? [Completeness, Spec §US4]

## Requirement Clarity

- [ ] CHK007 - Is "median note" defined for an even number of notes and is "longer" strict? [Clarity, Spec §Clarifications]
- [ ] CHK008 - Is the choice between two equally near chord tones defined? [Clarity, Spec §FR-002]
- [ ] CHK009 - Is it defined which note is "last" when two start together? [Clarity, Spec §Clarifications]
- [ ] CHK010 - Is the assignment of each report item to exactly one of the three counts unambiguous? [Clarity, contracts/boundary-and-loss.md]

## Requirement Consistency

- [ ] CHK011 - Is the step order of the mode (after lyric, before lift) consistent with the chord-tone guarantee? [Consistency, Spec §Assumptions]
- [ ] CHK012 - Do the "two separate lists" in FR-005 and the dialog labels in US3 scenario 3 name the same lists? [Consistency]
- [ ] CHK013 - Is FR-008's "export_report.json keeps its bytes" consistent with the summary being output-only? [Consistency, research.md]

## Acceptance Criteria Quality

- [ ] CHK014 - Does each AC have a named test with a planted input whose answer is known? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK015 - Does the AC-1 test requirement rule out a mode that changes nothing (the ledger fail case)? [Measurability, Spec §US1 scenario 2]
- [ ] CHK016 - Is "re-realising gives the same hash" tied to a named hash (canonical MIDI) and a named path (reproduce)? [Measurability, Spec §FR-003]

## Scenario and Edge Case Coverage

- [ ] CHK017 - Are sections with zero or one melody note covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK018 - Is the case where holding to the section end is still not long enough covered? [Edge Case, Spec §FR-002]
- [ ] CHK019 - Is a song without a lead track covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK020 - Are an empty song (no tracks) and a report with no items covered? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK021 - Is byte identity stated for songs without the mode and for every bundle file? [Non-Functional, Spec §SC-005]
- [ ] CHK022 - Is the preview's accessible name in the dialog specified? [Accessibility, Gap]
- [ ] CHK023 - Are offline and Qt-free core constraints stated? [Non-Functional, Spec §Assumptions]

## Dependencies and Assumptions

- [ ] CHK024 - Is the reliance on the existing MG-524 behaviour for AC-2 stated, with its refusal when the target changed? [Assumption, research.md]
