# Requirements Quality Checklist: section-end cadences (MG-1985)

**Purpose**: Unit tests for the requirements of the section-end cadence reading (cadence rules, key in force, edge cases, determinism)
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality item met. Reviewed by the feature agent on request
(autonomous run); items found unmet were fixed in the spec before ticking.

## Requirement Completeness

- [x] CHK001 - Are all cadence subtypes the reading can report listed with their rules? [Completeness, Spec §FR-003, §FR-004]
- [x] CHK002 - Is the source of the key in force defined for declared keys, key changes and the no-key case? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the output format (schema name and per-section fields) specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK004 - Are "final" and "penultimate" harmony defined with a concrete window length? [Clarity, Spec §FR-001, Clarifications]
- [x] CHK005 - Is "perfect" in the acceptance text mapped to a named subtype? [Clarity, Spec §Assumptions]
- [x] CHK006 - Is the difference between PAC and IAC stated with measurable conditions (root position, top note, leading-tone chord)? [Clarity, Spec §FR-003]
- [x] CHK007 - Is it defined which notes give the bass and the top? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK008 - Do the PAC rules in the spec and the contract agree (leading-tone chord gives IAC)? [Consistency, Spec §FR-003, contracts/section-cadence.md]
- [x] CHK009 - Is the half cadence rule consistent with the V of V acceptance scenario (any penultimate)? [Consistency, Spec §FR-003, US1]

## Acceptance Criteria Quality

- [x] CHK010 - Does each user story have Given/When/Then scenarios with expected subtype and key? [Acceptance Criteria, Spec §US1, §US2]
- [x] CHK011 - Is the planted failure (whole-song-key reading) stated as a scenario the test must reject? [Measurability, Spec §US1 scenario 2, §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are unlabelled, silent and single-harmony sections addressed with named reasons? [Edge Case, Spec §FR-004, Edge Cases]
- [x] CHK013 - Is a key change in the middle of a section addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Are minor keys and percussion tracks addressed? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK015 - Is determinism specified measurably (byte-identical JSON on rerun)? [Measurability, Spec §SC-003]
- [x] CHK016 - Are the Qt-free, offline and frozen-checker-unchanged constraints stated? [Constraint, Spec §FR-005]

## Dependencies & Assumptions

- [x] CHK017 - Is the assumption that only declared key changes are read (no modulation detection) documented? [Assumption, Spec §Assumptions]
