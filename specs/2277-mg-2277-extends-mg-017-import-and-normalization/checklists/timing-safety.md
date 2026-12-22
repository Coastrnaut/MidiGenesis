# Timing Safety Checklist: Correct an imported song's notation without changing its timing

**Purpose**: Requirements-quality review of MG-2277 (what may change, what never changes, refusals)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the item; it says nothing about implementation.

## Requirement Completeness

- [ ] CHK001 - Are the correctable fields named (opening key, opening meter, declared flag)? [Completeness, Spec §FR-001, FR-007]
- [ ] CHK002 - Is every never-changed item listed (note start, length, pitch, velocity, track; tempo changes; chords)? [Completeness, Spec §FR-002, FR-007]
- [ ] CHK003 - Are later meter changes, key changes and sections all covered by the re-anchoring rule? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK004 - Is "would move" defined (the item's tick is not a bar start under the corrected meter)? [Clarity, Spec §FR-003, Clarifications]
- [ ] CHK005 - Is the scope of a key correction (opening key only) unambiguous? [Clarity, Spec §FR-007]
- [ ] CHK006 - Are the valid key and meter ranges stated? [Clarity, Spec §Edge Cases, data-model]

## Requirement Consistency

- [ ] CHK007 - Do FR-003 and Acceptance Scenario 3 agree on refusal leaving the song unchanged? [Consistency, Spec §FR-003, US1/AC3]
- [ ] CHK008 - Is the chord rule consistent between the Clarifications and FR-007? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK009 - Are SC-001..SC-003 countable as percentages of notes, tempos and corrections? [Measurability, Spec §SC-001..SC-003]
- [ ] CHK010 - Is a planted revert named that makes the test fail? [Measurability, Spec §FR-006, SC-004]

## Scenario Coverage

- [ ] CHK011 - Is the no-change correction covered? [Coverage, Spec §US1/AC4]
- [ ] CHK012 - Is the undeclared-key case covered? [Coverage, Spec §Edge Cases]
- [ ] CHK013 - Is an allowed meter correction with later items (exact division) covered? [Coverage, Spec §Edge Cases]

## Dependencies and Assumptions

- [ ] CHK014 - Is it stated that stored songs and imports are unchanged unless a correction is applied? [Assumption, Spec §FR-005]
- [ ] CHK015 - Is the studio dialog wiring named as out of scope with its owner? [Assumption, Spec §Assumptions]
- [ ] CHK016 - Is the separation from the MIDI writer stated? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
