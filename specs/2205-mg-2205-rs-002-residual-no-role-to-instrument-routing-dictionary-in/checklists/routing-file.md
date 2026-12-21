# Routing File Requirements Checklist: MG-2205

**Purpose**: Requirements quality for the routing file's validation, byte identity and refusals
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are all fields of an entry (role, instrument, channel, program) and their ranges specified? [Completeness, Spec §FR-001, data-model]
- [ ] CHK002 - Is the content of a generated file (which tracks supply channel, program and name) defined? [Completeness, Spec §Assumptions]
- [ ] CHK003 - Is the report content for changed tracks specified? [Completeness, Spec §FR-005, contract]

## Requirement Clarity

- [ ] CHK004 - Is "uses it" defined as the channel and program written per track, with track names left alone? [Clarity, Spec §Clarifications]
- [ ] CHK005 - Is the numbering (1-based in the file) stated so a musician can edit without guessing? [Clarity, Spec §Assumptions]
- [ ] CHK006 - Are the refusal codes named for each kind of invalid file? [Clarity, contract]

## Requirement Consistency

- [ ] CHK007 - Is "an existing file is never rewritten" consistent with scenario 1 and the contract? [Consistency, Spec §Clarifications]
- [ ] CHK008 - Do the drum defaults (channel 10) agree between the edge cases and the data model? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK009 - Is byte identity without the option stated as a measurable comparison? [Measurability, Spec §SC-002, §FR-003]
- [ ] CHK010 - Is "nothing written on refusal" measurable (output folder and routing file unchanged)? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Are missing roles, extra roles, duplicates, unknown keys, bad ranges and oversize files each addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK012 - Is a channel clash between two roles addressed, with no silent change? [Edge Case, Spec §Clarifications]
- [ ] CHK013 - Is the multi-port export (--ports) addressed together with a dictionary? [Gap]

## Non-Functional

- [ ] CHK014 - Is it stated that the song itself is not changed and only local files are touched? [Safety, Spec §FR-006, Plan]

## Dependencies & Assumptions

- [ ] CHK015 - Are the dependencies MG-3582 and MG-3591 recorded? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads this checklist; it does not change the markers.
