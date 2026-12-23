# Round-Trip Fidelity Checklist: Controller curves survive the MIDI file (MG-3918)

**Purpose**: Unit tests for the requirements: controller equality, same-tick order, note order, the imported curve, the edited span, planted faults
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are all compared fields of a controller event listed (tick, type, number, value, order)? [Completeness, Spec §FR-001] — met: FR-001: tick, type, number, value and the order at one tick
- [x] CHK002 - Are all compared fields of a note listed? [Completeness, Spec §FR-002] — met: FR-002: order, start, length, pitch, velocity
- [x] CHK003 - Is the MIDI file version used for the round trip named? [Completeness, Clarifications] — met: Clarifications and FR-001: V3
- [x] CHK004 - Are both planted faults named with what each one changes? [Completeness, Spec §FR-005] — met: FR-005: resampled-curve keeps every other point; order-swapped swaps two events at one tick

## Requirement Clarity

- [x] CHK005 - Is "order at one tick" defined for events of different kinds? [Clarity, Spec §FR-001, Clarifications] — met: Clarifications and FR-001: by kind, then in the order added
- [x] CHK006 - Is "dense" quantified (points per tick span, count, a same-tick pair)? [Clarity, Spec §SC-002, Clarifications] — met: Clarifications: one point every 10 ticks over four bars, at least 100, two at one tick; SC-002
- [x] CHK007 - Is "the span" of an edit defined with its start and end (end exclusive)? [Clarity, Spec §Key Entities] — met: Key Entities: from the first redrawn point to just after the last
- [x] CHK008 - Is the note order defined by a stated key (start, then pitch)? [Clarity, Spec §FR-002] — met: FR-002: by start, then pitch

## Requirement Consistency

- [x] CHK009 - Do the edge case on a controller at a note-on's tick and FR-001's order rule agree? [Consistency, Spec §Edge Cases] — met: the edge case orders a controller before a note-on; FR-001 orders controllers among themselves; no conflict
- [x] CHK010 - Do FR-006 (bytes of songs that already round trip) and the version clarification (V1/V2 unchanged) agree? [Consistency] — met: FR-006 keeps the bytes and the version behaviour for other inputs; the clarification keeps V1/V2; consistent

## Acceptance Criteria Quality

- [x] CHK011 - Are the success criteria stated as 100% equality with no tolerance? [Measurability, Spec §SC-001..003] — met: SC-001..003: 100% equal
- [x] CHK012 - Is a failure of the planted faults stated as the comparison refusing them? [Measurability, Spec §SC-004] — met: SC-004: each fault makes the comparison fail

## Scenario and Edge Case Coverage

- [x] CHK013 - Are curve points at tick 0 and two points at one tick covered? [Coverage, Spec §Edge Cases] — met: Edge Cases: tick 0 and two points at one tick
- [x] CHK014 - Are the points inside the edited span required to be the redrawn ones (not only those outside it)? [Coverage, Spec §US2/AC2] — met: US2/AC2: the points inside the span are the redrawn ones
- [x] CHK015 - Is it stated which events the exporter adds on its own (the track's initial settings) and how the comparison treats them? [Gap] — met: FR-001 now names the events the export adds from track settings and says only those are left out (added in this review)

## Dependencies and Assumptions

- [x] CHK016 - Is the edit named as the piano roll's own expression edit (the one the studio uses)? [Assumption, Spec §Assumptions] — met: Assumptions: the piano roll expression edit the studio uses
- [x] CHK017 - Is "code only on a gap" bounded so that a fix keeps the other inputs' bytes? [Dependency, Spec §FR-006] — met: FR-006: a fix keeps the bytes of songs that already round trip and the version behaviour

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
