# Score Marks Fidelity Checklist: Score dynamics marks (MG-3917)

**Purpose**: Unit tests for the requirements: hairpin runs, pedal marks, tempo words, placement, the controllers item and unchanged bytes
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are the controllers that make hairpins named exactly (numbers, not "expression controllers")? [Completeness, Spec §FR-001] — met: FR-001 names controller 11 and controller 7
- [x] CHK002 - Is the press and release threshold of the sustain controller stated? [Completeness, Spec §FR-002] — met: FR-002: value 64 or more is a press, below 64 a release
- [x] CHK003 - Is it stated which part carries the tempo words? [Completeness, Spec §FR-003] — met: FR-003: the first part only
- [x] CHK004 - Is the text of the controllers item defined for all three cases (none, some, all written)? [Completeness, Spec §FR-004] — met: FR-004 and contracts/score-marks.md give the text for n == m, 0 < n < m and n == 0
- [x] CHK005 - Is it defined which controller events count as written? [Completeness, Spec §FR-004] — met: FR-004: events of a run that became a hairpin, and sustain events on a melodic part

## Requirement Clarity

- [x] CHK006 - Is "one direction" defined, including what breaks a run (an equal value, a turn)? [Clarity, Spec §FR-001, Assumptions] — met: Assumptions: an equal value or a change of direction breaks a run
- [x] CHK007 - Is "at least one beat" given a fixed length that does not depend on the meter? [Clarity, Spec §FR-001] — met: FR-001: one beat is one quarter note, whatever the meter
- [x] CHK008 - Is a "tempo run" defined as changes compared with the tempo before, with the place of the word? [Clarity, Spec §FR-003, Clarifications] — met: FR-003 and Clarifications: changes each slower than the tempo before; the word at the first change
- [x] CHK009 - Is the drum part identified by a rule the score export already uses? [Clarity, Assumptions] — met: Assumptions: the part the export already writes as a percussion part (drum role), corrected in this review

## Requirement Consistency

- [x] CHK010 - Do the edge cases on tempo runs agree with FR-003 and the clarification (one falling change gives no word)? [Consistency, Spec §Edge Cases] — met: Edge Cases rewritten in clarify: 120 then 110 gives no word; 120, 110, 100 gives "rit." at 110
- [x] CHK011 - Does SC-001's fixture (a ritardando of three points) match the run definition so that exactly one "rit." follows? [Consistency, Spec §SC-001] — met: SC-001 ritardando of three points = two falling changes = one "rit."
- [x] CHK012 - Do the drum-part rules agree between US1 scenario 4, FR-002 and the hairpin clarification? [Consistency, Spec §US1, Clarifications] — met: US1/AC4 and FR-002 leave pedal marks off the drum part; the clarification keeps hairpins there; no conflict

## Acceptance Criteria Quality

- [x] CHK013 - Are mark counts in SC-001 exact numbers rather than "at least"? [Measurability, Spec §SC-001] — met: SC-001: exactly 1 crescendo, 2 pedal starts, 2 pedal stops, 1 "rit."
- [x] CHK014 - Is "byte-identical" tied to a reference (the score before the change and the existing SHA pins)? [Measurability, Spec §SC-003] — met: SC-003: bytes equal to before the change, and the fidelity-check SHA pins unchanged
- [x] CHK015 - Is the planted fault named, with what it removes and what result counts as caught? [Measurability, Spec §SC-004] — met: SC-004: marks-missing removes the hairpins and must be refused

## Scenario and Edge Case Coverage

- [x] CHK016 - Are a press left open at the end, a repeated press and same-tick events covered? [Coverage, Spec §Edge Cases] — met: Edge Cases: open press closed at the last note end; repeated press gives no second start; same-tick events in stored order
- [x] CHK017 - Are runs that cross a bar line and overlapping controller 7 and 11 runs covered? [Coverage, Spec §Edge Cases, Clarifications] — met: Edge Cases: bar crossing; Clarifications: overlapping 7 and 11 runs give two hairpins
- [x] CHK018 - Is the case of controller events at or after the end of the score addressed? [Gap] — met: Edge Cases: events at or after the end of the score are not written and are counted (added in this review)

## Placement and Unchanged Bytes

- [x] CHK019 - Is the placement rule of a mark inside a note stated (as the tempo marks are placed)? [Completeness, Spec §FR-005] — met: FR-005: the tempo-mark rule, with an offset inside a note (made explicit in this review)
- [x] CHK020 - Is the order of marks at one tick defined (stops before starts)? [Gap] — met: FR-005 and Edge Cases: stops before starts at one tick (added in this review)
- [x] CHK021 - Is it stated that the MIDI export and stored songs do not change? [Completeness, Spec §FR-006] — met: FR-006: stored songs replay unchanged and the MIDI export does not change

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
