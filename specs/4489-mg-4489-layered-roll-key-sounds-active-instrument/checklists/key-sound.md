# Key sound Checklist: In the layered roll a key sounds with the active track's instrument

**Purpose**: Requirements-quality review: which roll answers for each keyboard, the edge cases, the test path and the plants
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/key-sound-track.md)

**Ownership**: reviewer-owned. `[x]` means an outside reader judged the item met; the author ticks none (lead's instruction).

## Requirement Completeness

- [ ] CHK001 - Is every place that makes a key sound in the layered roll listed (keyboard, drag sound, velocity lane), with none left out? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the single-track strip's behaviour stated for every state of the layered roll (another track, no track)? [Completeness, Spec §FR-002, US2]
- [ ] CHK003 - Is the second editor window's keyboard placed in or out of scope in words? [Completeness, Spec Edge Cases]
- [ ] CHK004 - Is "at the moment of the press" defined against a track change while a key is held? [Completeness, Spec §FR-001, §FR-005]

## Requirement Clarity

- [ ] CHK005 - Are program and channel numbers stated with their counting base (from 0 or from 1) everywhere they appear? [Clarity, Spec US1, §FR-003]
- [ ] CHK006 - Is "piano" defined as a program and channel, not only a word? [Clarity, Spec §FR-003]
- [ ] CHK007 - Is "the drum sound of the key's number" defined by channel and note number? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK008 - Do FR-001 and the clarification "always the layered roll for the shell's keyboard" agree when both rolls show the same track? [Consistency, Clarifications]
- [ ] CHK009 - Are the drum channel numbers (10 from 1, 9 from 0) used consistently in the spec and the plan? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK010 - Is the measure of "what was heard" named (the transport's loaded key) so SC-001 and SC-002 can be judged without listening? [Measurability, Clarifications, Spec §SC-001]
- [ ] CHK011 - Does each plant name the scenario it turns red? [Measurability, Spec §FR-008]
- [ ] CHK012 - Is SC-004 (green with MG-4519 taken out) stated with how it is shown? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Is a removed active track covered? [Edge Case, Spec Edge Cases]
- [ ] CHK014 - Is the drag sound switched off covered? [Edge Case, Clarifications]
- [ ] CHK015 - Is a locked or muted active track given an outcome for the key sound? [Gap]

## Dependencies and Assumptions

- [ ] CHK016 - Is the order with MG-4519 (same file, MG-4489 first) stated? [Dependency, Spec Edge Cases]
- [ ] CHK017 - Is the boundary with MG-4986 (other commands reading the single-track roll) stated? [Dependency, Clarifications]
- [ ] CHK018 - Is it stated that no new text is shown, so no owner wording is needed? [Assumption, Spec Assumptions]

## Notes

- `/speckit-implement` reads this file's state; it does not change the markers.
