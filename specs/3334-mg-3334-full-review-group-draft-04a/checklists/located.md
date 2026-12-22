# Requirements Quality Checklist: MG-3334 located differences and export risks

**Purpose**: Unit tests for the requirements of the located SMF diff, the export risk list and the score drop list
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are all fields of a diff event named, including the A and B values for length and velocity? [Completeness, Spec §FR-001, data-model.md]
- [x] CHK002 Is the set of diagnostic ids fixed for both lists? [Completeness, Spec §FR-004, §FR-005]
- [x] CHK003 Is the metre source of bar and beat stated, with a default when a file has none? [Completeness, Spec §FR-002]
- [x] CHK004 Is the song source, side effect and schema of `smf risks` stated? [Completeness, Clarifications, contracts/smf-located.md]

## Requirement Clarity

- [x] CHK005 Is the matching rule for length and velocity changes defined so a change is never a lost plus an added note? [Clarity, Spec §FR-004, research.md R1]
- [x] CHK006 Is "at risk" bounded by the writer's own rule (same key, same track)? [Clarity, Clarifications]
- [x] CHK007 Is the writer version named? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK008 Do FR-006 and SC-002 state the same equality with the export's rewrite count? [Consistency]
- [x] CHK009 Is the unchanged default output stated in both FR-003 and US1 scenario 4? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001 and SC-002 countable on named planted inputs? [Measurability]
- [x] CHK011 Does SC-004 name the planted-out behaviours? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK012 Are different PPQ, repeated equal notes and tracks missing from B covered? [Edge Cases]
- [x] CHK013 Is a non-4/4 metre covered? [Coverage, US1 scenario 5]
- [x] CHK014 Are moved unison doubles, key approximations and tuning gaps covered, including where a tuning gap is placed? [Coverage, US2, Clarifications]
- [x] CHK015 Is the misuse of --events with another --what covered? [Exception Flow, contracts/smf-located.md]

## Scope, Dependencies and Non-Functional

- [x] CHK016 Is the already-met MusicXML part named with its proving tests instead of being rebuilt? [Traceability, US3, research.md R4]
- [x] CHK017 Are the siblings MG-3335, MG-3337 and MG-3485 out of scope? [Scope, Input]
- [x] CHK018 Is "no exported file, golden, hash or existing output changes" stated, and is the parity-pinned compare left untouched? [Non-Functional, Spec §FR-007, plan.md]

## Re-run 2026-12-21 (Skill): determinism, contract, no-change guarantees

- [x] CHK019 Is the order of diff events specified, so repeated runs give the same bytes? [Clarity, Spec §FR-001, Clarifications]
- [x] CHK020 Is the refusal for `--events` with another `--what` mode specified with its diagnostic id and exit code in the spec, not only in the contract? [Gap, contracts/smf-located.md]
- [x] CHK021 Is the meaning of `exact` for a B tick that does not scale to A's PPQ consistent between the edge cases and the data model? [Consistency, Spec §Edge Cases, data-model.md]
- [x] CHK022 Is the empty result defined for identical files (no events) and for a song without notes (no risks)? [Coverage, Spec §US1, §Edge Cases]
- [x] CHK023 Is the "no bar" placement of a tuning gap (bar 0, beat 0) kept apart from the "bar from 1" rule of diff events? [Consistency, Spec §FR-001, Clarifications]
- [x] CHK024 Are the per-id counts of `smf risks` defined for all four risk ids? [Completeness, contracts/smf-located.md]

## Notes

- Reviewed 2026-12-21 against spec.md, plan.md, research.md, data-model.md and contracts/: all items met.
- Re-run review 2026-12-21: CHK019-024 met; CHK020 was met after adding the studio.usage.events edge case to the spec.
