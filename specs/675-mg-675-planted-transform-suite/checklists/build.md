# Build Requirements Quality Checklist: Planted-transform suite

**Purpose**: Merge-gate review of the requirements quality of MG-675 (R6-018), domain set "build"
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)
**Audience/timing**: autonomous feature agent before implement; the lead at merge

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is complete. `/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [x] CHK001 - Does every user story and behaviour (planting, determinism, verification) have Given/When/Then acceptance scenarios? [Completeness, Spec §User Stories 1-3]
- [x] CHK002 - Are negative cases (unknown transform, bad level, no source, no target, no inner voice) specified with their expected outcome? [Completeness, Spec §US1 AS3-AS4, FR-006]
- [x] CHK003 - Are all seven transforms and their four size levels defined with concrete values somewhere the spec or plan points to? [Completeness, Spec §FR-001, Plan §Frozen parameter grid]
- [x] CHK004 - Is every field of the label document listed with unit and base (ticks, 1-based bar and beat)? [Completeness, Spec §FR-003, FR-009, contracts/planted-labels.md]
- [x] CHK005 - Are all change kinds besides the occurrence itself (removed, replaced chords, moved notes) required to be labelled? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK006 - Are "top voice", "inner voice" and "source passage" defined unambiguously? [Clarity, Spec §Assumptions, Plan §Design]
- [x] CHK007 - Is "deterministic" defined measurably (byte-identical output song and label)? [Clarity, Spec §FR-005, SC-002]
- [x] CHK008 - Is "the label disagrees with the notes" broken into checkable problem kinds? [Clarity, Spec §FR-007, US3]
- [x] CHK009 - Are the success criteria measurable with explicit counts (672 plantings, 24 golden files, 1 test)? [Measurability, Spec §SC-001..SC-005]
- [x] CHK010 - Is "the planted set" and "the golden label files" defined (location, one per song, content)? [Clarity, Spec §FR-008, contracts §Planted set file]

## Requirement Consistency

- [x] CHK011 - Do the Clarifications (labels by construction, E04 grid, offline) agree with FR-001, FR-004 and FR-010? [Consistency, Spec §Clarifications]
- [x] CHK012 - Do the plan Assumptions (compile seed, shared seed per level, 1-based positions) agree with the spec Assumptions and the contract? [Consistency, Plan §Assumptions]
- [x] CHK013 - Are transform names identical in spec, plan, contract, schema and the frozen seed list? [Consistency]
- [x] CHK014 - Are the error codes the same in spec, data model and contract? [Consistency, Spec §FR-006]

## Error and Exit-code Semantics

- [x] CHK015 - Is it stated that this feature adds no CLI command or exit code (library refusals are named error codes, the R6-061 table is untouched)? [Consistency, Spec §Assumptions]
- [x] CHK016 - Is the behaviour on refusal specified as "no output written" rather than partial output? [Clarity, Spec §US1 AS3]

## Traceability

- [x] CHK017 - Does every acceptance scenario and success criterion map to the named test `core.r6_transform_suite`? [Traceability, Spec §SC-005, Plan §Test tool]
- [x] CHK018 - Is the evidence location named (`.autonomy/evidence/MG-675/`, logs with command, exit code, sha256, revision)? [Traceability, Plan §Evidence]
- [x] CHK019 - Are the predecessor inputs (MG-659 songs and seed list) referenced by path? [Traceability, Dependency, Spec §Assumptions]

## Constraints

- [x] CHK020 - Is the Qt-free core boundary stated for the library and its test? [Constraint, Spec §FR-010, Plan §Constitution Check]
- [x] CHK021 - Are offline default, zero outbound connections and 0 USD stated? [Constraint, Spec §FR-010, Clarifications]
- [x] CHK022 - Is it stated that no credentials or personal data appear in labels or evidence? [Constraint, Privacy, Gap]
- [x] CHK023 - Are lock rules (locked tracks, notes, chords never changed) specified? [Constraint, Plan §Constitution Check IV]
- [x] CHK024 - Is label independence from detectors and metrics required explicitly (labels by construction, no hint such as motif ids in the output)? [Constraint, Spec §FR-004]

## Edge Cases

- [x] CHK025 - Are edge cases for polyphonic top voice, end of song, MIDI range, multi-bar occurrences and drum tracks addressed? [Edge Case, Spec §Edge Cases]

## Notes

- Items are evaluated in the S4.1 review before /speckit-tasks.
