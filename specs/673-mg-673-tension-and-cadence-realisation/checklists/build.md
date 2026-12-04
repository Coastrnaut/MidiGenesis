# Build Requirements Quality Checklist: TENSION and CADENCE realisation (MG-673)

**Purpose**: Unit tests for the requirements of MG-673 (build domain set) before tasks and implementation
**Created**: 2026-12-04
**Audience**: autonomous feature agent and the lead at merge; depth: merge gate; scope: this feature (out of scope per P2)

`[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the implementation is done.

## Requirement Completeness

- [x] CHK001 - Does every behaviour in FR-001..FR-010 have at least one Given/When/Then acceptance scenario? [Completeness, Spec §User Scenarios]
- [x] CHK002 - Are negative cases specified for each declared field (TENSION not realisable, TENSION dynamics-only, cadence point not met)? [Completeness, Spec §US3]
- [x] CHK003 - Are the three realisation dimensions (density, register, dynamics) each given a direction for TENSION above and below 0.5? [Completeness, Spec §FR-001]
- [x] CHK004 - Is the position-in-form cue content (fields) and which engines read it fully specified? [Completeness, Spec §FR-004]
- [x] CHK005 - Are the cadence targets defined for every cadence type and every role class (line, bass, other pitched, drums)? [Completeness, Spec §US2]
- [x] CHK006 - Is the planted fixture set (songs, values, seeds) specified before implementation? [Completeness, Spec §FR-010, Plan §Planted fixtures]

## Requirement Clarity

- [x] CHK007 - Is "realised section tension index" defined with a computable formula (components, ranking, ties)? [Clarity, Spec §FR-003]
- [x] CHK008 - Is the threshold stated as a number with its statistic and unit of aggregation (per song, per seed)? [Clarity, Spec §SC-001]
- [x] CHK009 - Are "cadence point", "phrase end" and "section end" defined unambiguously? [Clarity, Spec §Key Entities, §US2]
- [x] CHK010 - Are "strong beat" and the split eligibility ("two sixteenths") defined? [Clarity, Plan §Assumptions]
- [x] CHK011 - Is "declared but not realised" defined by observable conditions rather than intent? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK012 - Do FR-006 and the Clarifications agree on the diagnostic code (`mgl.compile.no_effect`) and on no new code? [Consistency, Spec §Clarifications]
- [x] CHK013 - Do the spec Assumptions and plan Assumptions agree on THEME cells and the song-engine path? [Consistency]
- [x] CHK014 - Are hash-preservation statements (FR-007, US1-4, US2-3, SC-004) consistent with the plan's hash note (Design 7)? [Consistency]
- [x] CHK015 - Is the seed set consistent between spec scenarios, success criteria and the plan? [Consistency, Spec §SC-001]

## Error and Exit-Code Semantics

- [x] CHK016 - Is it stated that no new exit code is introduced and that the warning leaves the `mgl compile` exit code unchanged (R6-061 table)? [Error semantics, Spec §FR-006]
- [x] CHK017 - Is the severity, path and message content of each declared-not-realised warning specified? [Error semantics, Contract §Diagnostics]
- [x] CHK018 - Is the treatment of invalid TENSION values (outside 0..1, non-finite) specified? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria and Traceability

- [x] CHK019 - Does every acceptance scenario map to one of the named tests `core.r6_tension_realised` or `core.r6_cadence_realised`? [Traceability]
- [x] CHK020 - Is the evidence location and content (command, exit code, log sha256, revision) named? [Traceability, Spec §SC-005]
- [x] CHK021 - Are pinned-hash changes required to be listed with old and new hash in a named place? [Traceability, Spec §FR-008]
- [x] CHK022 - Are all success criteria objectively measurable without listening or participants? [Measurability, Spec §SC-001..SC-005]

## Constraints

- [x] CHK023 - Is the Qt-free core constraint stated for all changed modules? [Constraint, Spec §FR-009, Plan §Technical Context]
- [x] CHK024 - Are offline default, zero outbound connections and 0 USD stated? [Constraint, Spec §Clarifications]
- [x] CHK025 - Is it stated that evidence carries no credentials and no home-directory paths? [Constraint, Privacy, Gap]

## Edge Cases

- [x] CHK026 - Are TENSION 0.5, sections shorter than the cadence bar, cross-section approach notes, locked sections and register limits covered? [Edge Case, Spec §Edge Cases]

## Notes

- `/speckit-implement` reads checklist state; it does not modify markers.
