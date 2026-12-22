# Rights and Fallback Checklist: A sound file changed after its approval is not played or exported unnoticed

**Purpose**: Unit tests for the requirements of MG-4052 (approval follows content at every use, visible fallback, true export record)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it says nothing about the code.

## Requirement Completeness

- [ ] CHK001 - Are all studio uses that make sound or audio files named as points where the SoundFont is checked? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the outcome defined for a replaced, a deleted and a restored file each? [Completeness, Spec §FR-002, §FR-003, §FR-006]
- [ ] CHK003 - Are the exported record's contents after a replacement specified (what it names and what it never names)? [Completeness, Spec §FR-004]
- [ ] CHK004 - Is it stated what happens to audio rendered before the change (cached or loaded)? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK005 - Is "before any sound" defined in terms of an observable order (banner and status set before the transport plays)? [Clarity, Spec §FR-002]
- [ ] CHK006 - Is "visible banner" defined without relying on colour alone, and is the place it appears named? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is the cost of a check on an unchanged file quantified? [Clarity, Spec §FR-005]
- [ ] CHK008 - Are the settings used by the check (last applied, not half-typed fields) stated? [Clarity, Gap]

## Requirement Consistency

- [ ] CHK009 - Is the approval rule the same as MG-1347's (fingerprint, 2-second window), with no second rule? [Consistency, Spec §Assumptions]
- [ ] CHK010 - Do the edge cases agree with the requirements on what is and is not detected (read race, render race)? [Consistency, Spec §Edge Cases, §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK011 - Are the success criteria countable (uses, records, tries) and tied to the acceptance scenarios? [Measurability, Spec §SC-001..SC-005]
- [ ] CHK012 - Is a planted variant defined that fails without the check, without adding a product switch? [Acceptance Criteria, Spec §US3, §FR-008]

## Scenario Coverage

- [ ] CHK013 - Do the tests go the person's way (studio window offscreen, its panels and actions) for every use listed? [Coverage, Spec §FR-008]
- [ ] CHK014 - Is the case "oscillator already in use" covered (no FluidSynth or no SoundFont; not approved)? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK015 - Is it stated that nothing is downloaded or sent and the approval manifest is never written by a check? [Non-functional, Spec §FR-007]
- [ ] CHK016 - Is it stated that no menu, setting, command or file format is added? [Scope, Spec §Assumptions]
- [ ] CHK017 - Are only synthetic sound files and the substitute library named for the tests? [Assumption, Spec §Assumptions]

## Notes

- /speckit-implement reads checklist state but does not change it.
