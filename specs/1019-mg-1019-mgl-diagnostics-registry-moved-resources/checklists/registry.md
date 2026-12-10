# Registry Requirements Quality Checklist: MG-1019

**Purpose**: Unit tests for the requirements of the registry move, freshness/manifest digest rule and taxonomy refusal
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` = reviewer judged the requirement item satisfied (not implementation done). Defaults: standard depth,
PR reviewer.

## Requirement Completeness

- [x] CHK001 - Are the old and new registry paths and the line-ending rule move both stated? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the meaning of manifest mode `data` defined? [Completeness, Spec §FR-002]
- [x] CHK003 - Are all registry readers that change named? [Completeness, Spec §FR-004, FR-006]
- [x] CHK004 - Is it stated what does NOT move (grammar copies, census table)? [Completeness, Spec §FR-007, Assumptions]

## Requirement Clarity

- [x] CHK005 - Are the three refusal messages given verbatim with their numbering convention? [Clarity, Spec §US2]
- [x] CHK006 - Is the exit-code class of a refusal specified? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is the behaviour of `--write` with respect to the manifest specified? [Clarity, Spec §FR-003, Clarifications]

## Requirement Consistency

- [x] CHK008 - Are the spec's refusal messages consistent with the data model's forms? [Consistency]
- [x] CHK009 - Is the correction of the planning note (tools/evidence defaults out of scope) consistent with the scope? [Consistency, Spec §Sources]

## Acceptance Criteria Quality

- [x] CHK010 - Is the AC02 positive check tied to a pinned, independent value? [Measurability, Spec §US3, SC-004]
- [x] CHK011 - Are SC counts (3 refusals, 1 stale digest) testable? [Measurability, Spec §SC-002, SC-003]

## Scenario and Edge Coverage

- [x] CHK012 - Is the explicit `--registry` override behaviour stated? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is the treatment of historical records that print the old path stated? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is holdout isolation for the tests stated? [Non-Functional, Gap]

## Dependencies

- [x] CHK015 - Is the dependency on MG-1018's module and the additions to it stated? [Dependency, Spec §Assumptions]
- [x] CHK016 - Is it stated why the registry move cannot change compile output (the registry is not a compile input)? [Assumption, Spec §US3, FR-007]
