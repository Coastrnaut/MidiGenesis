# Score Marks Fidelity Checklist: Score dynamics marks (MG-3917)

**Purpose**: Unit tests for the requirements: hairpin runs, pedal marks, tempo words, placement, the controllers item and unchanged bytes
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 - Are the controllers that make hairpins named exactly (numbers, not "expression controllers")? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the press and release threshold of the sustain controller stated? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is it stated which part carries the tempo words? [Completeness, Spec §FR-003]
- [ ] CHK004 - Is the text of the controllers item defined for all three cases (none, some, all written)? [Completeness, Spec §FR-004]
- [ ] CHK005 - Is it defined which controller events count as written? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK006 - Is "one direction" defined, including what breaks a run (an equal value, a turn)? [Clarity, Spec §FR-001, Assumptions]
- [ ] CHK007 - Is "at least one beat" given a fixed length that does not depend on the meter? [Clarity, Spec §FR-001]
- [ ] CHK008 - Is a "tempo run" defined as changes compared with the tempo before, with the place of the word? [Clarity, Spec §FR-003, Clarifications]
- [ ] CHK009 - Is the drum part identified by a rule the score export already uses? [Clarity, Assumptions]

## Requirement Consistency

- [ ] CHK010 - Do the edge cases on tempo runs agree with FR-003 and the clarification (one falling change gives no word)? [Consistency, Spec §Edge Cases]
- [ ] CHK011 - Does SC-001's fixture (a ritardando of three points) match the run definition so that exactly one "rit." follows? [Consistency, Spec §SC-001]
- [ ] CHK012 - Do the drum-part rules agree between US1 scenario 4, FR-002 and the hairpin clarification? [Consistency, Spec §US1, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK013 - Are mark counts in SC-001 exact numbers rather than "at least"? [Measurability, Spec §SC-001]
- [ ] CHK014 - Is "byte-identical" tied to a reference (the score before the change and the existing SHA pins)? [Measurability, Spec §SC-003]
- [ ] CHK015 - Is the planted fault named, with what it removes and what result counts as caught? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK016 - Are a press left open at the end, a repeated press and same-tick events covered? [Coverage, Spec §Edge Cases]
- [ ] CHK017 - Are runs that cross a bar line and overlapping controller 7 and 11 runs covered? [Coverage, Spec §Edge Cases, Clarifications]
- [ ] CHK018 - Is the case of controller events at or after the end of the score addressed? [Gap]

## Placement and Unchanged Bytes

- [ ] CHK019 - Is the placement rule of a mark inside a note stated (as the tempo marks are placed)? [Completeness, Spec §FR-005]
- [ ] CHK020 - Is the order of marks at one tick defined (stops before starts)? [Gap]
- [ ] CHK021 - Is it stated that the MIDI export and stored songs do not change? [Completeness, Spec §FR-006]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
