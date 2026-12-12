# Requirements Quality Checklist: Absolute shared-run rule for short exact quotes

**Purpose**: Reviewer check of the run-rule requirements (definition, minimums, planted failures, rows and outcome,
determinism) before implementation.
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 - Is "shared exactly" defined by the step properties that must be equal? [Completeness, Spec §FR-001]
- [x] CHK002 - Are both run measures (notes, beats) defined, including where beats are measured? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the minimum notes and minimum beats given as numbers, and is it stated that both must be reached? [Completeness, Spec §FR-003, §Clarifications]
- [x] CHK004 - Is it stated when a match row exists for a run hit with zero n-gram overlap? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK005 - Is "beat" defined independently of the meter and the file's resolution? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is the rounding of off-grid ticks stated? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK007 - Do the outcome rule and the unchanged MG-669 overlap fields agree (FR-004 vs FR-006)? [Consistency]
- [x] CHK008 - Is the transposition behaviour consistent with the MG-669 screen's transposition rule? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK009 - Does each ledger row map to a scenario with its pass fixture and planted failure (share-only rule; flag any shared n-gram)? [Acceptance Criteria, Spec §User Stories 1-2]
- [x] CHK010 - Are success criteria stated as exact comparisons (overlap < 0.35, run >= 8 notes and 8 beats)? [Measurability, Spec §SC-001..003]

## Scenario and Edge Case Coverage

- [x] CHK011 - Is the boundary case (one note or one beat short of the rule) covered? [Edge Case, Spec §User Story 2]
- [x] CHK012 - Are lines with fewer than two notes covered? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK013 - Are offline, read-only, determinism and Qt-free stated? [Non-Functional, Spec §FR-007]
- [x] CHK014 - Is the cost of the run measure bounded by the existing screen limits? [Performance, Plan §Technical Context]

## Dependencies and Assumptions

- [x] CHK015 - Are the chosen minimums recorded as reversible, reported in every report, and open to later calibration? [Assumption, Spec §Assumptions]
- [x] CHK016 - Is the fixture rule (synthetic or project-owned) stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
