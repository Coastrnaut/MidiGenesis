# Recording and Timing Requirements Checklist: Record with a count-in

**Purpose**: Unit tests for the requirements of MG-1573 (count-in, take start, placement, export)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are the count-in choices (lengths, drums) and their defaults specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the click and drum sounds, channel and accents specified? [Completeness, Clarifications]
- [x] CHK003 - Is the count-in length defined from the tempo and meter at the record position? [Completeness, Assumptions]

## Requirement Clarity

- [x] CHK004 - Is "starts the take after it" defined precisely (clock origin and what happens to earlier notes)? [Clarity, Spec §FR-003]
- [x] CHK005 - Is "within one grid step" quantified (grid size and allowed human timing error)? [Clarity, Clarifications]
- [x] CHK006 - Is a note held from the count-in into the take addressed? [Clarity, Edge Cases]

## Requirement Consistency

- [x] CHK007 - Is the count-off (0 bars) behaviour consistent with recording before this feature? [Consistency, Edge Cases]
- [x] CHK008 - Is FR-005 (never in song, take or export) consistent with the playback-only plan entity? [Consistency, Key Entities]

## Acceptance Criteria Quality

- [x] CHK009 - Do SC-001 and SC-002 state exact counts and limits? [Measurability]
- [x] CHK010 - Does each AC-1 clause (click and drums, take start, placement, export) map to an acceptance scenario? [Traceability]

## Scenario and Edge Case Coverage

- [x] CHK011 - Is stopping during the count-in specified (no take, click stops, wording)? [Edge Case]
- [x] CHK012 - Is a missing MIDI output during the count-in specified? [Exception Flow]
- [x] CHK013 - Are other meters (for example 3/4) covered? [Coverage, Edge Cases]

## Non-Functional, Dependencies

- [x] CHK014 - Is the status text for the count-in and the take start specified? [Accessibility, Spec §FR-006]
- [x] CHK015 - Is it stated that the setting is session-only and never stored in the song? [Privacy/Data, Spec §FR-001]
- [x] CHK016 - Are the dependencies on the existing recording and MIDI output features stated? [Dependency, Plan]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
