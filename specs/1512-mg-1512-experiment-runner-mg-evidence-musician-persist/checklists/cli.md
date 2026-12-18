# Requirements review checklist: CLI contract, refusals, privacy and testability (MG-1512)

**Purpose**: Unit tests for the requirements of this feature (spec, plan, contract) before tasks
**Created**: 2026-12-18

`[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement quality

- [x] CHK001 - Is each of the four kept facts (range, renderer, time, revision) given a field and a format? [Completeness, Spec §FR-001, Data model]
- [x] CHK002 - Is the unit and valid interval of the excerpt defined? [Clarity, Spec §FR-003]
- [x] CHK003 - Is the source of the song length defined? [Clarity, Spec §FR-003]
- [x] CHK004 - Are refusals specified with codes for missing fields, bad range, no revision and a changed MIDI? [Completeness, Spec §FR-002..004]
- [x] CHK005 - Are length limits for the renderer and the text stated in the requirements, not only in the data model? [Consistency, Gap]
- [x] CHK006 - Is the accepted format of --heard-utc, and the refusal of a malformed time, specified? [Edge Case, Gap]
- [x] CHK007 - Is the secret scan of the record API (a secret-looking value refuses the report) stated as a requirement? [Non-Functional, Gap]
- [x] CHK008 - Is the reading of older text-only listen events defined? [Coverage, Spec §FR-005]
- [x] CHK009 - Is "nothing is written on any refusal" measurable? [Measurability, Spec §SC-002]

## Notes

- `/speckit-implement` reads this state; it does not change the markers.
