# Ranking Requirements Quality Checklist: Chebyshev and sweep rankers respect weak dominance

**Purpose**: Unit tests for the requirements of MG-1230 (ranking correctness and regression safety)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 - Is "weakly dominates" defined in terms of the existing dominance relation and its value basis? [Completeness, Spec §FR-001, Assumptions]
- [ ] CHK002 - Are requirements stated for both rankers named in the title (Chebyshev and sweep)? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK003 - Is the behaviour of the sweep aggregate (wins, mean rank) for a dominated candidate specified, not only the per-vector order? [Completeness, Spec §FR-002]
- [ ] CHK004 - Is the statement that Pareto and composite rankers are unchanged written down? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK005 - Is "tie" defined precisely (exact equality versus tolerance)? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is the tie-break among non-dominated tied members stated explicitly (resolved count, then id)? [Clarity, Spec §FR-003]
- [ ] CHK007 - Are the planted pool values and weights stated numerically for every acceptance scenario? [Clarity, Spec §User Stories 1-3]

## Requirement Consistency

- [ ] CHK008 - Is the "no augmentation" decision consistent between the assumptions, FR-004 (scores unchanged) and AC-3? [Consistency, Spec §Assumptions, §FR-004]
- [ ] CHK009 - Is the unknown-value handling consistent with the MG-647 single unknown policy? [Consistency, Spec §Clarifications, §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK010 - Does every acceptance criterion name its CTest test? [Measurability, Spec §User Stories]
- [ ] CHK011 - Does every behaviour acceptance criterion have a planted failure that the check must detect? [Measurability, Spec §SC-003]
- [ ] CHK012 - Is the sweep vector count for the planted pool stated so "every vector" is countable? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are identical vectors, dominance chains of three and mixed comparable/incomparable ties addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK014 - Is it stated why candidates with different scores never need reordering? [Coverage, Spec §Edge Cases; Plan research R2]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK015 - Are the Qt-free, offline and deterministic constraints stated? [Non-Functional, Spec §Assumptions]
- [ ] CHK016 - Is the schema-stability requirement (no new JSON keys) stated with the schema id? [Dependency, Spec §FR-004]
- [ ] CHK017 - Are the regression checks that guard MG-647 results named? [Traceability, Spec §User Story 3]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
