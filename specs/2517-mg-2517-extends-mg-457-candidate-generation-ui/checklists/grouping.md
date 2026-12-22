# Grouping Requirements Checklist: MG-2517 Extends MG-457 Candidate generation UI

**Purpose**: Unit tests for the requirements of the critique fact groups
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality item met, not that code is done.

## Requirement Completeness

- [x] CHK001 - Is the shared-fact key fully enumerated (each field named)? [Completeness, Spec §FR-001]
- [x] CHK002 - Does the label requirement list every part of the label (fact, rounds, counts, candidates, context values)? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the wording of a kept round without a stored candidate defined? [Completeness, Spec §Edge Cases, research.md R3]

## Requirement Clarity

- [x] CHK004 - Is it explicit that measured values do not split a group? [Clarity, Clarifications Q1]
- [x] CHK005 - Is it explicit that one call covers one loop? [Clarity, Clarifications Q2]

## Requirement Consistency

- [x] CHK006 - Do the ordering rules (groups by first round, rounds in round order) agree between FR-003 and Edge Cases? [Consistency]
- [x] CHK007 - Does the "no new command or screen" clarification agree with the Assumptions (shared rule only)? [Consistency, Clarifications Q3, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK008 - Are the fixture and expected group count stated (4 rounds, 3 groups)? [Measurability, Spec §SC-001]
- [x] CHK009 - Is the planted passed state described precisely enough to be built (one unlabelled row per round)? [Measurability, Spec §FR-005]

## Edge Case Coverage

- [x] CHK010 - Are empty input, different slice kinds and an all-rolled-back group covered? [Edge Case, Spec §Edge Cases, US1 scenario 3]

## Non-Functional Requirements

- [x] CHK011 - Is the read-only rule (no recompute, no provider, no record or schema change) stated? [Constraint, Spec §FR-004]
- [x] CHK012 - Is determinism stated? [Reliability, Spec §FR-003]

## Dependencies & Assumptions

- [x] CHK013 - Are the MG-374 record and the MG-457 list named as the sources? [Dependency, Spec header]

## Notes

- Reviewed by the feature agent right after generation.
