# Corpus Rules Checklist: Score the Lakh MIDI Dataset with every metric

**Purpose**: Unit tests for the requirements on corpus selection, privacy (no leak of dataset content), determinism and
the two-stage scoring
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Is every selection step research fixed (best track, score cut, mismatch exclusion, one per track, validity) stated with its position in the order? [Completeness, Spec §FR-003]
- [x] CHK002 Is a drop reason defined for every way a matched file can leave the corpus, including missing files and missing artists? [Completeness, Spec §FR-003, Edge Cases]
- [x] CHK003 Are the inputs whose sha256 is checked, and the source of the expected values, named? [Completeness, Spec §FR-002]
- [x] CHK004 Is the content of every output file (columns, order, header) specified? [Completeness, Spec §FR-008]
- [x] CHK005 Is the stage 2 population defined exactly, including whether validity-dropped matched files belong to it? [Completeness, Spec §Clarifications, FR-008]
- [x] CHK006 Are the attribution sources and their licence status named for the committed evidence? [Completeness, Spec §FR-013, US3]

## Requirement Clarity

- [x] CHK007 Are "pitched track" and "drum track" defined in terms of SMF chunks and channels? [Clarity, Spec §FR-004]
- [x] CHK008 Is "length" defined with its end point and the default tempo? [Clarity, Spec §FR-006]
- [x] CHK009 Is the 4/4 share defined with its denominator and the no-signature default? [Clarity, Spec §FR-005]
- [x] CHK010 Are tie rules stated for both the best-track step and the one-per-track step? [Clarity, Spec §FR-003]
- [x] CHK011 Is the artist key's casefolding, and the size of its limitation, specified? [Clarity, Spec §FR-007, Clarifications]
- [x] CHK012 Are the score distribution bins defined, including where a score of exactly 1.0 falls? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK013 Do the expected counts (895 removed, 18,110 left) refer to the same step boundary in Clarifications and SC-002? [Consistency, Spec §SC-002]
- [x] CHK014 Is the statement of scope in Assumptions consistent with the two-stage clarification (no leftover "LMD-matched only")? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK015 Can the determinism criterion be checked objectively (which runs, which files, which hashes compared)? [Measurability, Spec §SC-003]
- [x] CHK016 Is the no-leak criterion stated as a mechanical check over the committed files? [Measurability, Spec §SC-005]
- [x] CHK017 Is the accounting invariant (kept plus removed equals matched) stated as a checkable equality? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK018 Are refusal scenarios defined for a changed input file, a malformed match-score file and an existing output? [Coverage, Spec §US1, FR-015]
- [x] CHK019 Is the behaviour defined for a summary input table whose header or scorer hash does not match the MG-3703 format? [Coverage, Gap]
- [x] CHK020 Is it specified what happens to a file the selection parses but the batch scorer refuses? [Coverage, Gap]

## Privacy and Non-Functional

- [x] CHK021 Is it stated that outputs holding per-file rows may not be written inside a repository, and how that is guarded? [Privacy, Gap]
- [x] CHK022 Is it stated that the build, tests and gates never read or download the dataset, and that tests use synthetic inputs only? [Privacy, Spec §FR-014]
- [x] CHK023 Is the offline (no network) requirement stated for both commands? [Non-Functional, Spec §FR-011]
- [x] CHK024 Is the "no metric value changes" guard stated with a way to show it held? [Non-Functional, Spec §SC-006]

## Dependencies and Assumptions

- [x] CHK025 Is the dependency on MG-3703's command and table format stated, with no change to it? [Dependency, Spec §FR-009, Assumptions]
- [x] CHK026 Is it stated that stage 2 never blocks MG-3705? [Dependency, Spec §Clarifications, FR-009]

## Notes

- Reviewed 2026-12-18, 26/26. Fixed before ticking: CHK012 (bin edges in FR-008), CHK019 (FR-010 refusal), CHK020
  (Edge Cases), CHK021 (new FR-016, out-dir inside a Git working tree refused). Items are reviewed against spec.md, plan.md and contracts/cli.md before `/speckit-analyze`.
