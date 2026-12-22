# Export Requirements Quality Checklist: MusicXML export, part 1 of 2 (MG-2319)

**Purpose**: Unit tests for the requirements of the interchange report, performed onsets, legato text, score reimport,
schema validity and MIDI byte stability
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are all three interchange levels and the order in which they are reached defined? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 - Is it specified what the report says about schema validation, so no check is claimed that the product does not run? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the content of the read-back result (notes, kept, losses, error) named field by field? [Completeness, Contract]
- [x] CHK004 - Are the refusals of a score reimport (lock, unchanged, unreadable, inside the folder) all listed with their codes? [Completeness, Spec §FR-008, Edge Cases]
- [x] CHK005 - Is the stored provenance of a score reimport (author, reason, file name, hash) specified? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK006 - Is "off its written place" defined precisely (relative to the 1/32 group onset, per note of a chord)? [Clarity, Clarifications]
- [x] CHK007 - Is the unit and sign of the performed offset stated (ticks, performed minus written)? [Clarity, Data model]
- [x] CHK008 - Is a "legato run" defined (consecutive voice-1 onsets of one part with the legato marking)? [Clarity, Spec §FR-006, Plan]
- [x] CHK009 - Is "same music" for the unchanged refusal defined for scores? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK010 - Does the microtiming report item stay consistent with the new offsets (still listed, says onsets are kept)? [Consistency, Spec §FR-005]
- [x] CHK011 - Are the legato requirements consistent between the score (text written) and the report (no longer dropped)? [Consistency, Spec §FR-006]
- [x] CHK012 - Is the first-import command (`ws import`) explicitly left unchanged, consistent with the reimport-only scope? [Consistency, Assumptions]

## Acceptance Criteria Quality

- [x] CHK013 - Is each ledger acceptance item AC-1..AC-5 mapped to one named test with a planted fault? [Acceptance, Spec §FR-011]
- [x] CHK014 - Are the success criteria countable (0 ticks apart, exactly once per run, exactly one new version)? [Measurability, Spec §SC-002..SC-004]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are tied notes covered (offset on the first written piece only)? [Edge Case, Spec Edge Cases]
- [x] CHK016 - Is a negative offset at the song start covered? [Edge Case, Spec Edge Cases]
- [x] CHK017 - Is the export without a score (level none) covered as a scenario? [Coverage, Story 1 scenario 2]
- [x] CHK018 - Is a score with fewer parts than the song covered for reimport? [Coverage, Edge Cases]

## Non-Functional Requirements

- [x] CHK019 - Is MIDI byte stability stated as a requirement with a measurable outcome? [NFR, Spec §FR-009, §SC-005]
- [x] CHK020 - Is schema validity of every written score required, with the vendored schema named? [NFR, Spec §FR-010]
- [x] CHK021 - Is byte stability of scores that hold neither off-grid onsets nor legato stated? [NFR, Story 2 scenario 3, Plan constraints]
- [x] CHK022 - Are the Qt-free core and no-network constraints stated? [NFR, Plan Technical Context]

## Dependencies and Assumptions

- [x] CHK023 - Are the existing features this builds on named (MG-102, MG-648, MG-1392, MG-1603, MG-2117, MG-1266..1269)? [Dependency, Spec Current state]
- [x] CHK024 - Is the golden change (export report golden) named as expected, with old and new hashes to be reported? [Assumption, Plan]
- [x] CHK025 - Is it stated that note ends (release) stay on the grid and are out of scope? [Assumption]
