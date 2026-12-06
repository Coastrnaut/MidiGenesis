# Build Requirements Quality Checklist: Seam metrics (MG-756)

**Purpose**: Unit tests for the requirements of MG-756 (domain set: build), before /speckit-tasks
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the implementation
is done. Audience: the feature agent and the lead at merge; depth: merge gate.

## Requirement Completeness

- [x] CHK001 - Does every user story have Given/When/Then acceptance scenarios, including the negative cases (no boundary, no melody before, chord-map swap)? [Completeness, Spec §User Scenarios]
- [x] CHK002 - Is each of the six seam metrics defined per boundary with every unknown reason named? [Completeness, Spec §FR-004]
- [x] CHK003 - Is the song-level aggregation (mean, cadence share, unknown cases, confidence) specified for all six metrics? [Completeness, Spec §FR-005]
- [x] CHK004 - Are the freeze record's fields and the deviation entry's fields specified? [Completeness, Spec §FR-009]
- [x] CHK005 - Is the detectable failure "a definition changes after an engine feature started without a deviation entry" covered by a requirement and a self-test scenario? [Completeness, Spec §FR-010, Story 3]

## Requirement Clarity

- [x] CHK006 - Are "section boundary", "section before/after" and "engine feature has started" defined without ambiguity (ties, tick 0, shared starts)? [Clarity, Spec §Terms]
- [x] CHK007 - Are the window extents (bar holding B - 1, quarter-note windows) stated precisely enough to compute by hand? [Clarity, Spec §FR-004]
- [x] CHK008 - Is "the melody" tied to one existing product definition rather than a new one? [Clarity, Spec §FR-004]
- [x] CHK009 - Are the success criteria measurable (counts, exact values, tolerance 1e-9)? [Measurability, Spec §SC-001..SC-005]

## Requirement Consistency

- [x] CHK010 - Do the spec's worked-example values agree with the reader contract's worked example? [Consistency, Spec §Story 1, contract]
- [x] CHK011 - Do the requirements agree with the Clarifications (cards unchecked, offline only) and plan Assumptions A1-A5? [Consistency]
- [x] CHK012 - Is the cadence phrase-end mapping in the plan consistent with the cadence checker contract (section-derived phrase ends, span holding B - 1)? [Consistency, Plan §Design]

## Error and exit-code semantics

- [x] CHK013 - Is it stated that no new command and no new exit code is added (existing analyze exit classes only) and unknown values are reasons, not errors? [Consistency, Spec §FR-007, contracts/seam-api.md]

## Traceability

- [x] CHK014 - Does every acceptance scenario map to one of the three named tests, and is the evidence location named? [Traceability, Spec §SC-005, Plan §Evidence]
- [x] CHK015 - Is the "no generator source change" acceptance traceable to a check (governance scan plus diff evidence)? [Traceability, Spec §FR-011, SC-004]

## Constraints

- [x] CHK016 - Are the Qt-free core, offline-only (no file, no network, 0 USD) and determinism constraints stated? [Constraints, Spec §FR-012]
- [x] CHK017 - Is the cadence scope (diagnostic_unquantised/polyphonic) consumer rule stated so seam values are never pooled across scopes in primaries? [Constraints, Spec §FR-008]
- [x] CHK018 - Are privacy constraints (no credentials or user paths in outputs or evidence) stated? [Constraints, Gap]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
