# Decompiler Requirements Quality Checklist: MG-158 MGL decompiler

**Purpose**: Reviewer-owned audit of requirement completeness, clarity and testability (depth: standard; audience: lead reviewer)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean implementation is done.
`/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [x] CHK001 - Is the set of "supported events" enumerated exhaustively (which score fields are compared)? [Completeness, Spec §Clarifications]
- [x] CHK002 - Is every unsupported kind listed with its code, severity and what is kept or dropped? [Completeness, Spec §FR-003]
- [x] CHK003 - Are requirements stated for MIDI import warnings and malformed MIDI? [Completeness, Spec §FR-006]
- [x] CHK004 - Is the treatment of track engines, motifs and metadata (not regenerated, reported) specified? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [x] CHK005 - Is the duration/tuplet encoding rule precise enough to derive the expected text by hand? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is "chords split per bar" defined for chords that do not start on bar lines? [Clarity, Spec §Edge Cases]
- [x] CHK007 - Are filler section names and the tail rule unambiguous? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is the name sanitizing rule (characters, digits, keywords, duplicates) fully specified? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK009 - Are lock losses consistent with the MGL contract statement that v1 plans carry no locks? [Consistency, Contract §6]
- [x] CHK010 - Is the roundtrip equality consistent with the MG-157 compiler rules (theme/engine-less tracks, patch semantics)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 - Is the roundtrip measurable for generated songs as well as hand-written fixtures (which presets)? [Measurability, Spec §SC-001]
- [x] CHK012 - Are expected counts for the unsupported-kinds fixture specified independently of the implementation? [Measurability, Spec §SC-002]

## Scenario & Edge Case Coverage

- [x] CHK013 - Are empty compositions, empty tracks and compositions without sections or chords covered? [Coverage, Spec §Edge Cases]
- [x] CHK014 - Are overlapping/gapped sections and events after the last section addressed? [Coverage, Spec §Edge Cases]
- [x] CHK015 - Are values beyond MGL limits (tempo, duration terms) addressed? [Edge Case, Spec §Clarifications]

## Non-Functional, Security & Dependencies

- [x] CHK016 - Is the no-I/O, offline constraint stated (MIDI as bytes, no provider involvement)? [Security, Spec §FR-007]
- [x] CHK017 - Is a performance target stated for decompiling a full-length song? [Gap, Plan §Performance Goals]
- [x] CHK018 - Are provenance constraints stated for fixtures (hand-written or generated, no copied MIDI)? [Assumption, Gap]

## Evidence & Regression

- [x] CHK019 - Is preservation of historical fixtures and gates required explicitly? [Regression, Spec §FR-008]
- [x] CHK020 - Is the evidence to store per build configuration specified? [Traceability, Spec §SC-004]

- Lead review 2026-11-30 (lead session, independent of the implementing agent, not a human): items re-read against spec, plan and research; spot checks of documented limits (regression-lock digest vs hand-computed oracle, heuristic preview bound, lost chord locks on decompile, canon search bound, unverified GM1 key map); all items confirmed.
