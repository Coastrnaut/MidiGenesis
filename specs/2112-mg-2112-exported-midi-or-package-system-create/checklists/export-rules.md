# Export Rules Requirements Checklist: MG-2112

**Purpose**: Requirements quality for locked tracks, damaged versions and bend centring in the production export
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` = reviewer found the requirement-quality criterion met. Reviewed by the feature agent 2026-12-18; unmet items were fixed in the spec first.

## Requirement Completeness

- [x] CHK001 - Is the refusal code, exit code and message content (track number, name, key, tick) specified? [Completeness, Spec §FR-001, §Clarifications]
- [x] CHK002 - Is "unchanged" for locked notes defined by named note properties? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the outcome of reading a damaged version specified (typed error, never wrong music)? [Completeness, Spec §US2, §FR-003]
- [x] CHK004 - Is the place and value of the added centre bend specified? [Completeness, Spec §FR-004, §Clarifications]
- [x] CHK005 - Is the reporting of an added centre bend specified (line name, one per track)? [Completeness, Spec §FR-004, contracts/export-rules.md]

## Requirement Clarity

- [x] CHK006 - Is "locked change" defined, including unison moves and per-note locks? [Clarity, Spec §Key Entities, §Clarifications, §Edge Cases]
- [x] CHK007 - Is "older verified version" defined (which version, how read)? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is "centre" given as an exact value? [Clarity, Spec §Key Entities]

## Requirement Consistency

- [x] CHK009 - Do the spec's edge case and the data model agree on what the message counts for several locked changes? [Consistency, Spec §Edge Cases, data-model.md]
- [x] CHK010 - Do the files that get the centre bend (song file, stems, clips) agree between clarifications, FR-004 and the plan? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 - Are the success criteria countable (100%, byte-identical, 0 files)? [Measurability, Spec §SC-001..003]

## Scenario and Edge Case Coverage

- [x] CHK012 - Is the unlocked-track rewrite (no refusal) covered as an alternate flow? [Coverage, Spec §US1-3]
- [x] CHK013 - Are bends after the last note and tracks without notes covered? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is "already at centre" (no change) covered? [Coverage, Spec §US3-2]

## Dependencies and Assumptions

- [x] CHK015 - Is the scope limited to the production export with other exports named as later? [Scope, Spec §Assumptions]
- [x] CHK016 - Is "real destination" bounded to the readers available in the build (no DAW)? [Assumption, Spec §Assumptions]
- [x] CHK017 - Is it stated that the project is never modified and damage is made only in copies? [Spec §FR-005, §Assumptions]

## Notes

- Fixed during review: CHK009 (the message counts further changes, not tracks).
