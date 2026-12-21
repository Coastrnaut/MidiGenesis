# Data Compatibility and Import Correctness Checklist: MG-2177

**Purpose**: Unit tests for the requirements on saved bytes, old projects, the import map and the finding wording
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Is the saved form of the source track (key name, when written, allowed range) specified? [Completeness, Spec §FR-003, contracts/song-source-track.md]
- [ ] CHK002 Is the behaviour of loading a project saved before the feature specified? [Completeness, Spec §FR-003, US2]
- [ ] CHK003 Is it specified which created parts get a source track, including kept empty lanes? [Completeness, Spec §FR-001, Edge Cases]
- [ ] CHK004 Are the fields of the import report map (part, file track, name) defined? [Completeness, Spec §Key Entities, data-model.md]
- [ ] CHK005 Is the finding's extra data for the source track named? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK006 Is the numbering base (0-based stored, 1-based shown) stated without ambiguity? [Clarity, Spec §Assumptions]
- [ ] CHK007 Is "unique mapping" defined as exactly one candidate part among the parts of the warning's file track? [Clarity, Spec §FR-004, FR-006]
- [ ] CHK008 Is the message wording of the finding fixed (where the source track text goes, name left out when empty)? [Clarity, contracts/song-source-track.md]

## Requirement Consistency

- [ ] CHK009 Do the no-fallback rule (clarification 2) and FR-006 agree? [Consistency, Spec §Clarifications, FR-006]
- [ ] CHK010 Is the "source_track" key consistent with the existing "source" route rule (both or none) without conflict? [Consistency, research.md]
- [ ] CHK011 Does "no workspace schema change" agree with the plan's storage line? [Consistency, Spec §Clarifications, plan.md]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are format 0 files and conductor tracks covered? [Coverage, Spec §Edge Cases]
- [ ] CHK013 Is a malformed saved value (negative, too large, not a number) covered with an error code? [Edge Case, Spec §Edge Cases, contracts]
- [ ] CHK014 Is the behaviour for a song without the map (old songs) specified for the finding? [Coverage, Spec §FR-007]
- [ ] CHK015 Is a split file track (two channels) with candidates in both parts covered? [Coverage, Spec §US1 scenario 3]

## Acceptance Criteria Quality

- [ ] CHK016 Is the named acceptance test tied to each success criterion it proves? [Measurability, Spec §SC-001..SC-004, quickstart.md]
- [ ] CHK017 Is byte identity of songs without import measurable against existing fixtures? [Measurability, Spec §SC-003]

## Dependencies and Assumptions

- [ ] CHK018 Is the intended change of imported song output (new key) stated as an assumption, with precedent? [Assumption, Spec §Assumptions]
- [ ] CHK019 Is the Qt-free core constraint and .mgproj compatibility stated? [Dependency, Spec §FR-008]

## Notes

- Reviewed by the feature agent before analyze; see the review note below.
