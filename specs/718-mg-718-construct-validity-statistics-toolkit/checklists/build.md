# Build Requirements Quality Checklist: Construct-validity statistics toolkit

**Purpose**: Unit tests for the requirements of MG-718 (R6-146) at the merge gate
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation work is complete. `/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [x] CHK001 - Does every user story carry Given/When/Then scenarios, including a negative case (planted duplicate definition, constant metric, unknown-heavy metric)? [Completeness, Spec §User Stories]
- [x] CHK002 - Are the outputs of each statistic (estimate, interval, counts) listed for known groups, monotonicity, matrix, effective number and MTMM? [Completeness, Spec §FR-001..FR-007]
- [x] CHK003 - Are all four Campbell-Fiske comparisons specified, or is any omission stated? [Completeness, Spec §FR-007, Plan §A6]
- [x] CHK004 - Is the input format the toolkit reads (studio validity levels and matrix JSON) named? [Completeness, Spec §FR-008]
- [x] CHK005 - Are the edge cases (fewer than two songs, empty groups, constant metric, unknowns) given defined results? [Edge Case, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK006 - Is "effective number" defined by formula with the primary measure named? [Clarity, Spec §FR-005, Plan §A1]
- [x] CHK007 - Are "isotonic violation" and "dead zone" defined precisely, including tolerance and direction? [Clarity, Spec §FR-002, Plan §A4]
- [x] CHK008 - Is "about k" for independent metrics quantified (tolerance)? [Clarity, Spec §SC-003]
- [x] CHK009 - Is "song-level value" defined (mean over seeds and engine families)? [Clarity, Spec §FR-007, US3]
- [x] CHK010 - Is the clustering rule (average linkage, distance 1 - |rho|, cut at |rho| >= 0.8, tie order) defined? [Clarity, Spec §FR-006, Plan §A5]
- [x] CHK011 - Is the "hand-computed values" source (where the tables and their derivations live) named? [Clarity, Spec §FR-011]

## Requirement Consistency

- [x] CHK012 - Do FR-003 and the Clarifications agree on unknown handling (pairwise deletion, 20%) and Spearman primary? [Consistency, Spec §Clarifications]
- [x] CHK013 - Does the plan's single-package placement agree with Clarification Q1 and FR-009 (no second Holm, bootstrap or Spearman)? [Consistency, Plan §Summary]
- [x] CHK014 - Do the plan Assumptions contradict no FR? [Consistency, Plan §Assumptions]

## Error Semantics and Traceability

- [x] CHK015 - Are undefined results reported as values with a reason rather than errors, with no new exit code? [Clarity, Spec §US1 AS3, Contract]
- [x] CHK016 - Does every acceptance scenario map to one of the two named tests and the evidence file? [Traceability, Spec §FR-011]
- [x] CHK017 - Is each success criterion measurable (tolerances 1e-9, counts)? [Measurability, Spec §SC-001..SC-004]

## Constraints

- [x] CHK018 - Are offline operation, `python -I` and determinism (seed) stated? [Constraint, Spec §FR-010]
- [x] CHK019 - Is it stated that no product code (Qt-free core) changes and that the toolkit never runs the CLI? [Constraint, Spec §Assumptions]
- [x] CHK020 - Is it stated that outputs and evidence carry no credentials or personal paths? [Constraint, Gap]
