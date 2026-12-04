# Audit Requirements Quality Checklist: RP-173 Round 5 traceability

**Purpose**: Validate that the audit requirements are complete, clear, evidence-based and reproducible before implementation
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Is the set of features in scope enumerated by id range and source path? [Completeness, Spec §FR-002]
- [x] CHK002 - Are both FR and SC ids required to be covered, not FR only? [Completeness, Spec §FR-002, §SC-001]
- [x] CHK003 - Are the outputs (report, JSON, helper) named with paths? [Completeness, Spec §FR-011, Plan §Outputs]
- [x] CHK004 - Is a top-10 list required with a defined ranking rule? [Completeness, Spec §FR-009, Clarifications]

## Requirement Clarity

- [x] CHK005 - Are "direct", "indirect" and "none" defined with objective rules? [Clarity, Spec §FR-003]
- [x] CHK006 - Is "assertion statement" defined concretely? [Clarity, Spec Clarifications]
- [x] CHK007 - Is "attributed to the feature" defined for test files? [Clarity, Spec §FR-003, Assumptions]
- [x] CHK008 - Are the risk tiers defined with ordering and assignment rules? [Clarity, Spec §FR-007]
- [x] CHK009 - Is the source of CLI command and MCP tool names defined? [Clarity, Spec Clarifications]

## Requirement Consistency

- [x] CHK010 - Is the include-graph approximation of "linked by a test target" consistent between FR-006 and Assumptions? [Consistency]
- [x] CHK011 - Do the edge-case rules for ranges and shared files agree with FR-003? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK012 - Is the hand verification sample size and spread quantified? [Measurability, Spec §FR-005, §SC-002]
- [x] CHK013 - Is the proposal count and its targeting rule measurable? [Measurability, Spec §SC-004]
- [x] CHK014 - Is the sum check for per-feature counts stated? [Measurability, Spec §SC-001]

## Evidence and Edge Cases

- [x] CHK015 - Is every direct and indirect row required to carry file:line evidence? [Coverage, Spec §FR-004]
- [x] CHK016 - Is the handling of a citation without assertion specified? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is the handling of specs with no FR/SC specified? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Are the heuristic's limits stated so the counts are not read as proof? [Assumption, Spec §Assumptions]

## Privacy, No-Network and Boundaries

- [x] CHK019 - Is network use limited to `git fetch` and provider calls excluded? [Non-Functional, Spec §FR-010]
- [x] CHK020 - Are product, test, CMake, preset and scripts/ changes excluded? [Boundary, Spec §FR-010]

## Reproducibility

- [x] CHK021 - Is the audited commit required to be recorded and used for every read? [Reproducibility, Spec §FR-001]
- [x] CHK022 - Is a re-run equality criterion defined? [Reproducibility, Spec §SC-005, Quickstart]

## Notes

- Items evaluated by the feature agent against spec, plan and contracts before analyze.
