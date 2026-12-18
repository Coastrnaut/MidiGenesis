# Scoring and Contract Requirements Checklist: MG-3637 CHART v2 beside v1

**Purpose**: Unit tests for the requirements of the v2 formulas, freeze, v1 invariance and the analyze contract
**Created**: 2026-12-17
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the v2 role formula fully specified (pair set, weights, credit, scale, clipping)? [Completeness, Spec §FR-004]
- [x] CHK002 - Is the v2 velocity formula fully specified (band, eligibility, credit, scale, aggregation)? [Completeness, Spec §FR-006]
- [x] CHK003 - Is the median and percentile rule stated so v2 uses exactly v1's rules? [Completeness, Clarifications]
- [x] CHK004 - Is the content of the frozen definition (version, formulas, parameters) and where it is committed documented? [Completeness, Spec §FR-003, contracts/chart-v2-definition.txt]
- [x] CHK005 - Are all fields of the chart_v2 output block named? [Completeness, data-model.md]
- [x] CHK006 - Is the error behaviour for an unreadable, oversized, empty or wrong-type O defined? [Completeness, Spec §Edge Cases, contracts/analyze-contract.md]

## Requirement Clarity

- [x] CHK007 - Is "capped at the band" defined unambiguously (overlap with O's P5..P95, margin 0)? [Clarity, Spec §FR-006, Assumptions]
- [x] CHK008 - Is "semitone pitch-class clash" quantified as interval classes {1, 11} with no exemptions? [Clarity, Spec §FR-009]
- [x] CHK009 - Is lane identity between O and the candidate defined (dialect lane code)? [Clarity, Spec §FR-004]
- [x] CHK010 - Is "pitched lane" defined consistently with v1 and MG-3636's lane class? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK011 - Do the spec's FRs, the plan's design notes and the frozen definition text state the same formulas? [Consistency]
- [x] CHK012 - Is the v2 composite defined with the same profile, weights and unknown rules as v1 except the two terms? [Consistency, Spec §FR-008]
- [x] CHK013 - Is the "no redistribution" rule stated consistently for role (missing lanes) and velocity (ineligible candidate lanes)? [Consistency, Spec §FR-005, §FR-006]

## Acceptance Criteria Quality

- [x] CHK014 - Is v1 invariance measurable (byte-identical without O; identical v1 fields with O)? [Measurability, Spec §SC-001]
- [x] CHK015 - Are the cap and band outcomes stated as exact expected numbers on planted inputs? [Measurability, Spec §SC-002, §SC-003, US2, US3]
- [x] CHK016 - Is the freeze verifiable by a pinned hash value? [Measurability, Spec §SC-004, plan]

## Scenario and Edge Case Coverage

- [x] CHK017 - Are missing O lanes, extra candidate lanes, sparse lanes and zero-span lanes each covered by a requirement and a scenario? [Coverage, Spec §FR-005, §FR-007, US2, US3]
- [x] CHK018 - Are the unknown cases (O with fewer than two lanes, no eligible lane, no joint time) defined with no neutral fallback and no division by zero? [Edge Case, Spec §Edge Cases]
- [x] CHK019 - Is the candidate-with-one-lane case (v1 role unknown, v2 role computed) addressed? [Edge Case, Clarifications]

## Non-Functional, Privacy and Contract

- [x] CHK020 - Is it stated that the core computation stays Qt-free with no network or file access? [Non-Functional, Spec §FR-010]
- [x] CHK021 - Is computing v2 on the 200 private titles explicitly excluded, and are fixtures required to hold no private data? [Privacy, Spec §FR-011, plan Constitution Check]
- [x] CHK022 - Are the CLI flag, MCP property and core option named, with holdout refusal and size limit for the O file? [Contract, contracts/analyze-contract.md]
- [x] CHK023 - Is the harmonic-overlap diagnostic explicitly excluded from every score? [Clarity, Spec §FR-009, US4]
- [x] CHK024 - Are research's four conditions mapped to concrete requirements? [Traceability, Assumptions, research.md]
- [x] CHK025 - Is the performance expectation for adding O stated? [Non-Functional, plan Technical Context]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
