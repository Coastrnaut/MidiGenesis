# Key sound Checklist: In the layered roll a key sounds with the active track's instrument

**Purpose**: Requirements-quality review: which roll answers for each keyboard, the edge cases, the test path and the plants
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/key-sound-track.md)

**Ownership**: reviewer-owned. `[x]` means an outside reader judged the item met; the author ticks none (lead's instruction).

## Requirement Completeness

- [x] CHK001 - Is every place that makes a key sound in the layered roll listed (keyboard, drag sound, velocity lane), with none left out? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the single-track strip's behaviour stated for every state of the layered roll (another track, no track)? [Completeness, Spec §FR-002, US2]
- [x] CHK003 - Is the second editor window's keyboard placed in or out of scope in words? [Completeness, Spec Edge Cases]
- [x] CHK004 - Is "at the moment of the press" defined against a track change while a key is held? [Completeness, Spec §FR-001, §FR-005]

## Requirement Clarity

- [x] CHK005 - Are program and channel numbers stated with their counting base (from 0 or from 1) everywhere they appear? [Clarity, Spec US1, §FR-003]
- [x] CHK006 - Is "piano" defined as a program and channel, not only a word? [Clarity, Spec §FR-003]
- [x] CHK007 - Is "the drum sound of the key's number" defined by channel and note number? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK008 - Do FR-001 and the clarification "always the layered roll for the shell's keyboard" agree when both rolls show the same track? [Consistency, Clarifications]
- [x] CHK009 - Are the drum channel numbers (10 from 1, 9 from 0) used consistently in the spec and the plan? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 - Is the measure of "what was heard" named (the transport's loaded key) so SC-001 and SC-002 can be judged without listening? [Measurability, Clarifications, Spec §SC-001]
- [x] CHK011 - Does each plant name the scenario it turns red? [Measurability, Spec §FR-008]
- [x] CHK012 - Is SC-004 (green with MG-4519 taken out) stated with how it is shown? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK013 - Is a removed active track covered? [Edge Case, Spec Edge Cases]
- [x] CHK014 - Is the drag sound switched off covered? [Edge Case, Clarifications]
- [x] CHK015 - Is a locked or muted active track given an outcome for the key sound? [Gap]

## Dependencies and Assumptions

- [x] CHK016 - Is the order with MG-4519 (same file, MG-4489 first) stated? [Dependency, Spec Edge Cases]
- [x] CHK017 - Is the boundary with MG-4986 (other commands reading the single-track roll) stated? [Dependency, Clarifications]
- [x] CHK018 - Is it stated that no new text is shown, so no owner wording is needed? [Assumption, Spec Assumptions]

## Notes

- `/speckit-implement` reads this file's state; it does not change the markers.
- CHK001 to CHK004 and CHK006 to CHK018 ticked by hand from the outside reader's `closeout/boxes-gate12.md` (read at 6ce317f03b).
  The reader's remark on CHK013: an outcome is stated, but the product makes the next track active instead of playing piano.
  CHK005 stays open (not met: the counting base is missing in Background and US1 AS1).
- CHK005 ticked by hand from the outside reader's `closeout/converge-small-g14.md` (read at df291d4928), after the text was corrected.
