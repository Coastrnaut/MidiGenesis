# Role Reading Requirements Quality Checklist: A song exported by MidiGenesis is read back with its own track roles

**Purpose**: Unit tests for the English of the role reading requirements (MG-4177), before implementation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/role-reading.md](../contracts/role-reading.md)

**Ownership**: `[x]` means a reviewer who did not write the spec judged the requirement-quality item met. It does not
mean the work is done. Every box starts open.

## Requirement Completeness

- [ ] CHK001 - Are both reading versions named, with the exact names that the code, the contract and the readers list use? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the default reading stated for every reader, including readers that call the import without options? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are all places that ask for `names_v2` named (File > Import MIDI and any other entry that shares its import command)? [Completeness, Spec §FR-002, Plan §Summary]
- [ ] CHK004 - Is the list of tracks whose role came from their name specified (contents, order, when empty)? [Completeness, Spec §FR-006]
- [ ] CHK005 - Is it stated what the song, its saved file and its history hold about the reading? [Completeness, Spec §FR-012]

## Requirement Clarity

- [ ] CHK006 - Is "a name says a role" defined precisely: case, which spaces are trimmed, the allowed separators, the digit count? [Clarity, Spec §FR-003]
- [ ] CHK007 - Is it explicit that short forms (ARP, MEL, KEYS) and role words inside longer names say nothing, with the reason? [Clarity, Spec §Clarifications, Edge Cases]
- [ ] CHK008 - Is the exact text of the message sentence given, with the order of the tracks and the form of track and role names? [Clarity, Spec §FR-007]
- [ ] CHK009 - Is "the file track name" distinguished from the song track name (the " chN" suffix, the readable-text cleaning) for matching and for the message? [Clarity, Spec §Edge Cases, §Clarifications]

## Requirement Consistency

- [ ] CHK010 - Is mark precedence stated the same way in the clarifications, FR-004, User Story 1 scenario 4 and the contract (mark kept, nothing said, track not listed)? [Consistency, Spec §FR-004]
- [ ] CHK011 - Does the channel 10 rule agree between FR-005, User Story 3 and the contract, including percussion on channel 10? [Consistency, Spec §FR-005]
- [ ] CHK012 - Are the frozen items in FR-011 consistent with the assumptions (export writes the role name for an unnamed track) and with the empty-lane reading kept as it is? [Consistency, Spec §FR-011, §Assumptions]
- [ ] CHK013 - Do FR-002 and the readers list name the same single `names_v2` reader? [Consistency, Spec §FR-002, Contract §Readers]

## Acceptance Criteria Quality

- [ ] CHK014 - Is "byte for byte" defined for what is compared (the song, the report) and in which cases (program_v1; names_v2 without role names)? [Measurability, Spec §FR-009, §SC-002]
- [ ] CHK015 - Are the planted faults stated so that each fails a named criterion (instrument alone, a names_v2 default)? [Measurability, Spec §SC-001, §SC-004]
- [ ] CHK016 - Does SC-001 fix the file under test (13 tracks, one per role, each with an instrument that alone reads as another role)? [Measurability, Spec §SC-001]

## Scenario Coverage

- [ ] CHK017 - Are a foreign file without role names and a non-studio reader of a file with role names both covered by scenarios? [Coverage, Spec §User Story 2]
- [ ] CHK018 - Is the bass-by-register interaction covered (a named track is never moved; another track may still be picked)? [Coverage, Spec §FR-008, Edge Cases]
- [ ] CHK019 - Is the import preview covered, i.e. is it stated which roles it shows? [Coverage, Spec §FR-013]

## Edge Case Coverage

- [ ] CHK020 - Are a file track that plays on several channels, the role "other", four-digit numbers and two separators addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK021 - Is the case of a damaged file opened leniently addressed (does the reading still apply)? [Edge Case, Gap]
- [ ] CHK022 - Is a non-ASCII or empty track name addressed? [Edge Case, Gap]

## Dependencies & Assumptions

- [ ] CHK023 - Is the hand-over to MG-3974 stated (what the list gives it, which surfaces it adds), with the lead's ruling named? [Dependency, Spec §Clarifications, §Assumptions]
- [ ] CHK024 - Is the readers list (AC-4) complete enough to judge: every reader named with its purpose and reading, and a rule for readers not listed or added later? [Completeness, Contract §Readers]
- [ ] CHK025 - Is the assumption that MidiGenesis's own exports carry role names justified, and is what happens to its tracks named otherwise stated? [Assumption, Spec §Assumptions]
