# Canonic and Fugal Forms Requirements Quality Checklist: MG-230

**Purpose**: Unit tests for the MG-230 requirements (completeness, clarity, consistency, measurability, coverage) before and during implementation review
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the lead reviewer judged the requirements-quality criterion satisfied; it does not mean implementation work is complete. `/speckit-implement` reads this state but never changes markers.

## Requirement Completeness

- [x] CHK001 - Is an exact interval/time relationship (delay, ratio, step offset) specified for each of the six forms? [Completeness, Spec §FR-003..FR-008]
- [x] CHK002 - Are the permitted delay ranges (whole beats vs whole bars) defined for every canon form? [Completeness, Spec §FR-003, §FR-004]
- [x] CHK003 - Is the subject length defined for augmentation, stretto and exposition for every allowed span length? [Completeness, Spec §FR-006..FR-008]
- [x] CHK004 - Are the voice ranges for each form documented so copied notes are guaranteed inside the register? [Completeness, Spec §Clarifications]
- [x] CHK005 - Is the behaviour for time not covered by imitation (free counterpoint) specified for every form? [Completeness, Spec §Clarifications, §FR-006..FR-008]
- [x] CHK006 - Are all typed error codes and their triggering conditions listed? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK007 - Is "consonance" defined by explicit interval classes and evaluation points (beat onsets)? [Clarity, Spec §FR-002]
- [x] CHK008 - Is "scale step" transposition defined independently of the register, including what happens to fifths that become diminished? [Clarity, Spec §FR-004, research.md]
- [x] CHK009 - Is "entries overlap" in the stretto quantified (entry distance vs subject length)? [Clarity, Spec §FR-007]
- [x] CHK010 - Is "countersubject is not a transposition of the subject" stated in a verifiable way? [Clarity, Spec §FR-008]
- [x] CHK011 - Are voice identities in a single-part output (velocity per voice, voices interface) unambiguous? [Clarity, Spec §FR-001, §Clarifications]

## Requirement Consistency

- [x] CHK012 - Are the voice-order requirements (ordered vs crossing allowed) consistent with the pitch relationships of each form (e.g. unison canon crossing, diminution an octave above)? [Consistency, Spec §FR-002..FR-008]
- [x] CHK013 - Are the shared rules consistent with MG-229's counterpoint rules where they overlap (consonance classes, parallels)? [Consistency, Spec §FR-002]
- [x] CHK014 - Is the catalog count change (177 -> 183) consistent across spec, plan and documentation tasks? [Consistency, Spec §FR-010]

## Acceptance Criteria Quality

- [x] CHK015 - Are the seed, context and metre matrix and the variety threshold quantified? [Measurability, Spec §SC-001]
- [x] CHK016 - Is the distinctness criterion stated against named comparable existing strategies and against the other new forms? [Measurability, Spec §SC-002]
- [x] CHK017 - Is the method for deriving voices of existing single-part canons specified independently of their implementation? [Measurability, Spec §Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK018 - Are 3/4 and 6/8 metres addressed for delays, subject lengths and halved durations? [Coverage, Spec §Edge Cases]
- [x] CHK019 - Are minimum span and register boundaries defined (exact thresholds 4 bars, 24 semitones)? [Edge Case, Spec §FR-009]
- [x] CHK020 - Is the bounded-search exhaustion path specified as a typed failure rather than a degraded result? [Exception Flow, Spec §Edge Cases]
- [x] CHK021 - Are spans whose length is not a multiple of the stretto group or exposition structure addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional, Locks, Offline and Licence

- [x] CHK022 - Is it stated that context chords (including locked chords) are only read and never modified? [Locks, Spec §Edge Cases]
- [x] CHK023 - Is determinism per seed and the absence of any network or I/O path stated for the core? [Offline, Spec §FR-010, plan Constitution Check]
- [x] CHK024 - Is a performance bound (time per strategy, search bound) specified? [Non-Functional, plan Technical Context]
- [x] CHK025 - Are provenance and licence (original MIT implementation, no copied subjects) documented? [Licence, research.md]
- [x] CHK026 - Is the absence of new dependencies stated? [Dependency, plan]

## Evidence and Regression

- [x] CHK027 - Are the required evidence artefacts (red phase, Debug/Release/core logs, exit codes, test counts) enumerated? [Evidence, plan, quickstart]
- [x] CHK028 - Is preservation of the 118 baseline fingerprints and the MG-222..229 fixtures an explicit requirement? [Regression, Spec §FR-010, §SC-004]

## Notes

- Items left unchecked for the lead reviewer.

- Lead review 2026-11-30 (lead session, independent of the implementing agent, not a human): items re-read against spec, plan and research; spot checks of documented limits (regression-lock digest vs hand-computed oracle, heuristic preview bound, lost chord locks on decompile, canon search bound, unverified GM1 key map); all items confirmed.
