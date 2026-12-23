# Role Reading Requirements Quality Checklist: A song exported by MidiGenesis is read back with its own track roles

**Purpose**: Unit tests for the English of the role reading requirements (MG-4177), before implementation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/role-reading.md](../contracts/role-reading.md)

**Ownership**: `[x]` means a reviewer who did not write the spec judged the requirement-quality item met. It does not
mean the work is done. Every box starts open.

## Requirement Completeness

- [x] CHK001 - Are both reading versions named, with the exact names that the code, the contract and the readers list use? [Completeness, Spec §FR-001] (right, rechecks/round3-boxes-m.md: FR-001 `program_v1`, `names_v2`; contract and data model use the same)
- [x] CHK002 - Is the default reading stated for every reader, including readers that call the import without options? [Completeness, Spec §FR-002] (right, rechecks/round3-boxes-m.md: FR-002 every reader unless it names `names_v2`; contract "none passes a reading")
- [x] CHK003 - Are all places that ask for `names_v2` named (File > Import MIDI and any other entry that shares its import command)? [Completeness, Spec §FR-002, Plan §Summary] (right, rechecks/round3-boxes-m.md: FR-002 File > Import MIDI and the Develop idea panel, the only two callers in the code)
- [x] CHK004 - Is the list of tracks whose role came from their name specified (contents, order, when empty)? [Completeness, Spec §FR-006] (right, rechecks/round3-boxes-m.md: FR-006 order of creation, empty under `program_v1`)
- [x] CHK005 - Is it stated what the song, its saved file and its history hold about the reading? [Completeness, Spec §FR-012] (right, rechecks/round3-boxes-m.md: FR-012, Clarifications)

## Requirement Clarity

- [x] CHK006 - Is "a name says a role" defined precisely: case, which spaces are trimmed, the allowed separators, the digit count? [Clarity, Spec §FR-003] (right, rechecks/round3-boxes-m.md: FR-003 A to Z only, spaces and tabs, one space, _ or -, 1 to 3 digits; FR-003 is the exact rule)
- [x] CHK007 - Is it explicit that short forms (ARP, MEL, KEYS) and role words inside longer names say nothing, with the reason? [Clarity, Spec §Clarifications, Edge Cases] (right in the second reading of rechecks/round3-boxes-m.md, 2026-12-23: Clarifications give the reason for short forms, Edge Cases bullet 1 the one for role words inside longer names; first reading wrong: the second reason was missing)
- [x] CHK008 - Is the exact text of the message sentence given, with the order of the tracks and the form of track and role names? [Clarity, Spec §FR-007] (right, rechecks/round3-boxes-m.md: FR-007 exact sentence, track order, the name the song shows; Clarifications)
- [x] CHK009 - Is "the file track name" distinguished from the song track name (the " chN" suffix, the readable-text cleaning) for matching and for the message? [Clarity, Spec §Edge Cases, §Clarifications] (right, rechecks/round3-boxes-m.md: FR-003 "as the file writes it, before the import adds chN"; FR-007 "the name the song shows")

## Requirement Consistency

- [x] CHK010 - Is mark precedence stated the same way in the clarifications, FR-004, User Story 1 scenario 4 and the contract (mark kept, nothing said, track not listed)? [Consistency, Spec §FR-004] (right, rechecks/round3-boxes-m.md: Clarifications, FR-004, US1 AC4, contract step 1, the same)
- [x] CHK011 - Does the channel 10 rule agree between FR-005, User Story 3 and the contract, including percussion on channel 10? [Consistency, Spec §FR-005] (right in the second reading of rechecks/round3-boxes-m.md, 2026-12-23: contract step 2, FR-005, US3, data-model.md and smf.cpp:1090-1092 give the same for channel 10 and for every other channel; first reading wrong: contract step 2 gave "Drums" on channel 1 the drum role)
- [x] CHK012 - Are the frozen items in FR-011 consistent with the assumptions (export writes the role name for an unnamed track) and with the empty-lane reading kept as it is? [Consistency, Spec §FR-011, §Assumptions] (right, rechecks/round3-boxes-m.md: FR-011, Assumptions, Edge Cases, an empty lane keeps its reading)
- [x] CHK013 - Do FR-002 and the readers list name the same single `names_v2` reader? [Consistency, Spec §FR-002, Contract §Readers] (right, rechecks/round3-boxes-m.md: contract, first row, the only `names_v2`)

## Acceptance Criteria Quality

- [x] CHK014 - Is "byte for byte" defined for what is compared (the song, the report) and in which cases (program_v1; names_v2 without role names)? [Measurability, Spec §FR-009, §SC-002] (right, rechecks/round3-boxes-m.md: FR-009 song and report, both cases; SC-002)
- [x] CHK015 - Are the planted faults stated so that each fails a named criterion (instrument alone, a names_v2 default)? [Measurability, Spec §SC-001, §SC-004] (right, rechecks/round3-boxes-m.md: SC-001 instrument alone, SC-004 names_v2 default, SC-006 drum role off channel 10)
- [x] CHK016 - Does SC-001 fix the file under test (13 tracks, one per role, each with an instrument that alone reads as another role)? [Measurability, Spec §SC-001] (right, rechecks/round3-boxes-m.md: SC-001 one track per role; the drums track is the named exception)

## Scenario Coverage

- [x] CHK017 - Are a foreign file without role names and a non-studio reader of a file with role names both covered by scenarios? [Coverage, Spec §User Story 2] (right, rechecks/round3-boxes-m.md: US2 AC1 and AC2)
- [x] CHK018 - Is the bass-by-register interaction covered (a named track is never moved; another track may still be picked)? [Coverage, Spec §FR-008, Edge Cases] (right, rechecks/round3-boxes-m.md: FR-008, Edge Cases)
- [x] CHK019 - Is the import preview covered, i.e. is it stated which roles it shows? [Coverage, Spec §FR-013] (right, rechecks/round3-boxes-m.md: FR-013, Clarifications)

## Edge Case Coverage

- [x] CHK020 - Are a file track that plays on several channels, the role "other", four-digit numbers and two separators addressed? [Edge Case, Spec §Edge Cases] (right, rechecks/round3-boxes-m.md: Edge Cases, all four)
- [x] CHK021 - Is the case of a damaged file opened leniently addressed (does the reading still apply)? [Edge Case, Gap] (right, rechecks/round3-boxes-m.md: last edge case; the "Gap" tag is old)
- [x] CHK022 - Is a non-ASCII or empty track name addressed? [Edge Case, Gap] (right, rechecks/round3-boxes-m.md: Edge Cases "An empty name, or a name with letters outside A to Z"; the "Gap" tag is old)

## Dependencies & Assumptions

- [x] CHK023 - Is the hand-over to MG-3974 stated (what the list gives it, which surfaces it adds), with the lead's ruling named? [Dependency, Spec §Clarifications, §Assumptions] (right, rechecks/round3-boxes-m.md: Clarifications Q3 with the lead's ruling, FR-006, Assumptions)
- [ ] CHK024 - Is the readers list (AC-4) complete enough to judge: every reader named with its purpose and reading, and a rule for readers not listed or added later? [Completeness, Contract §Readers] (wrong in rechecks/round3-boxes-m.md: the chart import reads the file itself and was not named; wrong again in its second reading: Clarifications and Assumptions still gave it `program_v1`; corrected again 2026-12-23, another reader judges it)
- [x] CHK025 - Is the assumption that MidiGenesis's own exports carry role names justified, and is what happens to its tracks named otherwise stated? [Assumption, Spec §Assumptions] (right, rechecks/round3-boxes-m.md: Assumptions, when names are roles, and MEL keeps today's reading)
