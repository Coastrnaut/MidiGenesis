# Plan Fidelity Checklist: Album keeps planned values (MG-4154)

**Purpose**: Unit tests for the requirements on stored values, old albums, the output contract and planted faults
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the criterion; it says nothing about code.

## Requirement Completeness

- [x] CHK001 - Are the stored song values (key, tempo, energy) and where they come from named for both `--mgl` and `--song`? [Completeness, Spec §Key Entities]
- [x] CHK002 - Is the behaviour for a new slot (no plan before) stated, including whether the song values are stored? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the song version that the values were read from part of the stored data? [Completeness, Data model §SongValues]
- [x] CHK004 - Is the refused case (slot already holds a song) kept as today with nothing stored? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK005 - Is "differs" defined for tempo and for key so that two readers decide the same way? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK006 - Is "unknown" tied to a precise condition (filled slot without stored song values)? [Clarity, Spec §FR-004]
- [x] CHK007 - Is the help sentence's wording given exactly, so a test can look for it? [Clarity, Contract §Help]
- [x] CHK008 - Is it clear which ids the planted cases use when their songs are added? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK009 - Do FR-006 and the contract agree that the stage record bytes stay unchanged while a `plan` list is added beside it? [Consistency, Spec §FR-006]
- [x] CHK010 - Is the energy rule (shown, never named) the same in FR-003, Edge Cases and the data model? [Consistency]
- [x] CHK011 - Do the album JSON rules (written only when known) agree with SC-002 (old albums byte for byte)? [Consistency, Spec §SC-002]

## Acceptance Criteria Quality

- [x] CHK012 - Does SC-001 state for every one of the 14 cases which difference is expected? [Measurability, Spec §SC-001, Clarifications]
- [x] CHK013 - Does each AC have a named planted fault the test must reject? [Coverage, Spec §FR-007]
- [x] CHK014 - Is each AC traced to an FR and a test name? [Traceability, quickstart]

## Scenario and Edge Case Coverage

- [x] CHK015 - Is a later change of the song (newer version after add-track) addressed in what is shown? [Coverage, Data model §PlanEntry current_version]
- [x] CHK016 - Are tempo changes inside a song (later TEMPO lines) excluded from the comparison in writing? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is `song` on a track without a branch defined as refused? [Edge Case, Contract §Album JSON]

## Constraints and Dependencies

- [x] CHK018 - Is it stated that no MGL schema or grammar change is needed and that MG-3824's fixture files and hashes stay as they are? [Assumption, Plan §Constraints]
- [x] CHK019 - Is the boundary with MG-4117 (record versions, bible per receipt) written down? [Dependency, Spec §Assumptions]
- [x] CHK020 - Is it stated which song kinds the change covers (MGL plans and song files added by add-track; GUI album panel uses the same store)? [Coverage, Gap]

## Notes

- Review 2026-12-22: CHK001, CHK013, CHK015 and CHK020 needed spec fixes first (song values for `--song`; four planted
  faults in FR-007 and SC-003; newer song version as an edge case; song kinds covered in Assumptions); CHK014 needed the
  AC column in quickstart.md. All 20 items then met. `/speckit-implement` reads these markers and does not change them.
