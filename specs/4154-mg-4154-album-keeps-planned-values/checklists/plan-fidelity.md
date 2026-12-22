# Plan Fidelity Checklist: Album keeps planned values (MG-4154)

**Purpose**: Unit tests for the requirements on stored values, old albums, the output contract and planted faults
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the criterion; it says nothing about code.

## Requirement Completeness

- [ ] CHK001 - Are the stored song values (key, tempo, energy) and where they come from named for both `--mgl` and `--song`? [Completeness, Spec §Key Entities]
- [ ] CHK002 - Is the behaviour for a new slot (no plan before) stated, including whether the song values are stored? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the song version that the values were read from part of the stored data? [Completeness, Data model §SongValues]
- [ ] CHK004 - Is the refused case (slot already holds a song) kept as today with nothing stored? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK005 - Is "differs" defined for tempo and for key so that two readers decide the same way? [Clarity, Spec §FR-003, Clarifications]
- [ ] CHK006 - Is "unknown" tied to a precise condition (filled slot without stored song values)? [Clarity, Spec §FR-004]
- [ ] CHK007 - Is the help sentence's wording given exactly, so a test can look for it? [Clarity, Contract §Help]
- [ ] CHK008 - Is it clear which ids the planted cases use when their songs are added? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK009 - Do FR-006 and the contract agree that the stage record bytes stay unchanged while a `plan` list is added beside it? [Consistency, Spec §FR-006]
- [ ] CHK010 - Is the energy rule (shown, never named) the same in FR-003, Edge Cases and the data model? [Consistency]
- [ ] CHK011 - Do the album JSON rules (written only when known) agree with SC-002 (old albums byte for byte)? [Consistency, Spec §SC-002]

## Acceptance Criteria Quality

- [ ] CHK012 - Does SC-001 state for every one of the 14 cases which difference is expected? [Measurability, Spec §SC-001, Clarifications]
- [ ] CHK013 - Does each AC have a named planted fault the test must reject? [Coverage, Spec §FR-007]
- [ ] CHK014 - Is each AC traced to an FR and a test name? [Traceability, quickstart]

## Scenario and Edge Case Coverage

- [ ] CHK015 - Is a later change of the song (newer version after add-track) addressed in what is shown? [Coverage, Data model §PlanEntry current_version]
- [ ] CHK016 - Are tempo changes inside a song (later TEMPO lines) excluded from the comparison in writing? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Is `song` on a track without a branch defined as refused? [Edge Case, Contract §Album JSON]

## Constraints and Dependencies

- [ ] CHK018 - Is it stated that no MGL schema or grammar change is needed and that MG-3824's fixture files and hashes stay as they are? [Assumption, Plan §Constraints]
- [ ] CHK019 - Is the boundary with MG-4117 (record versions, bible per receipt) written down? [Dependency, Spec §Assumptions]
- [ ] CHK020 - Is it stated which song kinds the change covers (MGL plans and song files added by add-track; GUI album panel uses the same store)? [Coverage, Gap]
