# Local Refinement Requirements Quality Checklist: MG-280 Local refinement

**Purpose**: Reviewer-owned "unit tests for the requirements" of local refinement (known objectives, preserved constraints, locks, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked; depth Standard; audience: lead reviewer (PR).

## Requirement Completeness

- [x] CHK001 - Are the acceptance rules of all four methods specified, including thresholds? [Completeness, Spec §FR-003..FR-006]
- [x] CHK002 - Are all inputs (region, operators, budget, seed, objectives, constraint) and outputs (best, front, counts, trajectory, log) defined? [Completeness, Spec §FR-001, §FR-008]
- [x] CHK003 - Is the preservation guarantee (outside region, locks, constraint) stated for every returned state, including beam and Pareto states? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK004 - Is "outside the region" defined by onset in ticks? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is the random-draw rule for annealing specified so that T0 = 0 equals hill climbing exactly? [Clarity, Spec §FR-004]
- [x] CHK006 - Is the beam duplicate rule (canonical form) and tie order specified? [Clarity, Spec §FR-005, §Clarifications]
- [x] CHK007 - Is the Pareto "best" selection and archive bound specified? [Clarity, Spec §FR-006, §Clarifications]

## Requirement Consistency

- [x] CHK008 - Is the dominance definition consistent with MG-274's Pareto ranking (same textbook definition)? [Consistency, Assumption]
- [x] CHK009 - Are lock guarantees consistent with MG-277 (moves only through catalog operators)? [Consistency, Spec §FR-002]

## Acceptance Criteria Quality

- [x] CHK010 - Is the known objective's optimum exactly computable from the fixture? [Measurability, Spec §SC-001]
- [x] CHK011 - Are the "accepts a worsening move" and "non-dominated archive" criteria objectively checkable? [Measurability, Spec §SC-003, §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK012 - Is behaviour defined when every proposal is refused or rejected by the constraint? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is a start state that violates the constraint covered? [Exception Flow, Spec §US3]
- [x] CHK014 - Are cancellation and time budget outcomes specified? [Coverage, Spec §US3]

## Non-Functional, Dependencies and Constraints

- [x] CHK015 - Are budget bounds (proposals, beam width, archive size) quantified? [Non-Functional, Spec §FR-005, §FR-006]
- [x] CHK016 - Is the offline, Qt-free, deterministic requirement stated? [Non-Functional, Spec §FR-010]
- [x] CHK017 - Are primary sources recorded with claims, limitations and their verification status? [Traceability, research.md]
- [x] CHK018 - Is the evidence for native gates specified? [Traceability, Plan §Constitution Check]

## Notes

- Reviewer-owned; `/speckit-implement` reads but never toggles these markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked region-restricted moves through MG-277 operators with out-of-region audits, annealing equal to hill climbing at T0 = 0, and the capped non-dominated archive; MG-280's own dominance test should be unified with MG-274's Pareto code later. Primary sources are recorded as pending register verification (follow-up for the lead).
