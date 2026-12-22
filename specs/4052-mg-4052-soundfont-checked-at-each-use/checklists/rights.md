# Rights and Fallback Checklist: A sound file changed after its approval is not played or exported unnoticed

**Purpose**: Unit tests for the requirements of MG-4052 (approval follows content at every use, visible fallback, true export record)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality criterion met; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 - Are all studio uses that make sound or audio files named as points where the SoundFont is checked? [Completeness, Spec §FR-001] (met: FR-001 names preview, play, paused load, meters, key audition, instrument browser, export and export assistant (export assistant added at review))
- [x] CHK002 - Is the outcome defined for a replaced, a deleted and a restored file each? [Completeness, Spec §FR-002, §FR-003, §FR-006] (met: FR-002 (replaced), FR-006 (deleted), FR-003 (restored); US1/1, US1/4, US1/3)
- [x] CHK003 - Are the exported record's contents after a replacement specified (what it names and what it never names)? [Completeness, Spec §FR-004] (met: FR-004 and US2/1 (names the oscillator, never the old fingerprint or licence))
- [x] CHK004 - Is it stated what happens to audio rendered before the change (cached or loaded)? [Completeness, Spec §Clarifications] (met: Clarifications Q2 (earlier audio may replay; caches cleared; nothing new rendered from the changed file), FR-002)

## Requirement Clarity

- [x] CHK005 - Is "before any sound" defined in terms of an observable order (banner and status set before the transport plays)? [Clarity, Spec §FR-002] (met: FR-002 now says "before the sound source is loaded or played" (fixed at review); contract tests column)
- [x] CHK006 - Is "visible banner" defined without relying on colour alone, and is the place it appears named? [Clarity, Spec §Clarifications] (met: Clarifications Q1 (warning sign and text, never colour alone; panel banner and the action status))
- [x] CHK007 - Is the cost of a check on an unchanged file quantified? [Clarity, Spec §FR-005] (met: FR-005 (one look at size and times, no new read); SC via ac04 in contracts)
- [x] CHK008 - Are the settings used by the check (last applied, not half-typed fields) stated? [Clarity, Gap] (met: FR-001 now says the settings last applied (fixed at review; was a gap); plan R3)

## Requirement Consistency

- [x] CHK009 - Is the approval rule the same as MG-1347's (fingerprint, 2-second window), with no second rule? [Consistency, Spec §Assumptions] (met: Assumptions (MG-1347 rule unchanged); plan R2)
- [x] CHK010 - Do the edge cases agree with the requirements on what is and is not detected (read race, render race)? [Consistency, Spec §Edge Cases, §Assumptions] (met: Edge Cases (read race keeps MG-1347 evidence) and Assumptions (render race out of scope) agree; the post-export check was removed at plan time)

## Acceptance Criteria Quality

- [x] CHK011 - Are the success criteria countable (uses, records, tries) and tied to the acceptance scenarios? [Measurability, Spec §SC-001..SC-005] (met: SC-001 5 of 5 uses, SC-002 0 records, SC-003 1 of 1, SC-004 1 of 1, SC-005 existing tests; each maps to US1/US2/US3)
- [x] CHK012 - Is a planted variant defined that fails without the check, without adding a product switch? [Acceptance Criteria, Spec §US3, §FR-008] (met: US3 and FR-008; plan R5 (oracle over an observation from the kept result, no product switch))

## Scenario Coverage

- [x] CHK013 - Do the tests go the person's way (studio window offscreen, its panels and actions) for every use listed? [Coverage, Spec §FR-008] (met: FR-008 and the Independent Tests of US1/US2 (studio offscreen, Preview, Play, auditions, export))
- [x] CHK014 - Is the case "oscillator already in use" covered (no FluidSynth or no SoundFont; not approved)? [Coverage, Spec §Edge Cases] (met: Edge Cases (oscillator already in use: nothing checked without FluidSynth or SoundFont; not approved: checked) and Clarifications Q3)

## Non-Functional Requirements

- [x] CHK015 - Is it stated that nothing is downloaded or sent and the approval manifest is never written by a check? [Non-functional, Spec §FR-007] (met: FR-007)
- [x] CHK016 - Is it stated that no menu, setting, command or file format is added? [Scope, Spec §Assumptions] (met: Assumptions (no new menu item, setting, file format or command))
- [x] CHK017 - Are only synthetic sound files and the substitute library named for the tests? [Assumption, Spec §Assumptions] (met: Assumptions (substitute library, no real SoundFont); FR-008 synthetic SoundFonts)

## Notes

- /speckit-implement reads checklist state but does not change it.
