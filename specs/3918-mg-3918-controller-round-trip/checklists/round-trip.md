# Round-Trip Fidelity Checklist: Controller curves survive the MIDI file (MG-3918)

**Purpose**: Unit tests for the requirements: controller equality, same-tick order, note order, the imported curve, the edited span, planted faults
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 - Are all compared fields of a controller event listed (tick, type, number, value, order)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are all compared fields of a note listed? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the MIDI file version used for the round trip named? [Completeness, Clarifications]
- [ ] CHK004 - Are both planted faults named with what each one changes? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 - Is "order at one tick" defined for events of different kinds? [Clarity, Spec §FR-001, Clarifications]
- [ ] CHK006 - Is "dense" quantified (points per tick span, count, a same-tick pair)? [Clarity, Spec §SC-002, Clarifications]
- [ ] CHK007 - Is "the span" of an edit defined with its start and end (end exclusive)? [Clarity, Spec §Key Entities]
- [ ] CHK008 - Is the note order defined by a stated key (start, then pitch)? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK009 - Do the edge case on a controller at a note-on's tick and FR-001's order rule agree? [Consistency, Spec §Edge Cases]
- [ ] CHK010 - Do FR-006 (bytes of songs that already round trip) and the version clarification (V1/V2 unchanged) agree? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK011 - Are the success criteria stated as 100% equality with no tolerance? [Measurability, Spec §SC-001..003]
- [ ] CHK012 - Is a failure of the planted faults stated as the comparison refusing them? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are curve points at tick 0 and two points at one tick covered? [Coverage, Spec §Edge Cases]
- [ ] CHK014 - Are the points inside the edited span required to be the redrawn ones (not only those outside it)? [Coverage, Spec §US2/AC2]
- [ ] CHK015 - Is it stated which events the exporter adds on its own (the track's initial settings) and how the comparison treats them? [Gap]

## Dependencies and Assumptions

- [ ] CHK016 - Is the edit named as the piano roll's own expression edit (the one the studio uses)? [Assumption, Spec §Assumptions]
- [ ] CHK017 - Is "code only on a gap" bounded so that a fix keeps the other inputs' bytes? [Dependency, Spec §FR-006]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
