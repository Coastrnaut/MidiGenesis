# Report Version Requirements Checklist: Theme fragment search needs a longer minimum fragment

**Purpose**: Validate the quality of the MG-3845 requirements (minimum rule, v1 stability, naming the change, planted runs)
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean code is done.

## Requirement Completeness

- [ ] **text changed 12-31, to be read again** CHK001 - Is the minimum fragment rule given as a formula with its bounds (theme length minus 1, caller minimum)? [Completeness, Spec §FR-001]
- [ ] **text changed 12-31, to be read again** CHK002 - Are the JSON fields that name the change listed? [Completeness, Spec §FR-002, data-model]
- [x] CHK003 - Is the behaviour for an unknown report version specified? [Gap, contract]

## Requirement Clarity

- [x] CHK004 - Is "no fragment hits in the distractors" defined by span (start tick inside the distractor's bars)? [Clarity, Spec §US1 scenario 1]
- [x] CHK005 - Are the planted fragments' length and kind (direct, inverted) stated? [Clarity, Spec §US1 scenario 2]

## Requirement Consistency

- [ ] **text changed 12-31, to be read again** CHK006 - Do the edge case for short themes and FR-001's cap agree? [Consistency, Spec §Edge Cases, FR-001]
- [x] CHK007 - Is "version 1 stays the default" consistent across spec, plan and contract? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [x] CHK008 - Are the success counts measurable (0 of 6 spans, 2 of 2 planted, 3 of 3 returns)? [Measurability, Spec §SC-001..003]
- [x] CHK009 - Is the version 1 reference (15 fragment hits, fixed JSON hash) concrete? [Measurability, Spec §Clarifications]

## Scenario Coverage

- [x] CHK010 - Are planted bad runs (a hit in a distractor, a missing fragment) specified? [Exception Flow, Spec §US3]
- [x] CHK011 - Is it stated that the gated MG-3046 check and fixture stay unchanged? [Coverage, Spec §Assumptions]

## Dependencies & Assumptions

- [ ] **text changed 12-31, to be read again** CHK012 - Is predecessor MG-3046 and the absence of CLI/MCP emitters recorded? [Dependency, Spec §Assumptions]

## Additional Coverage

- [x] CHK013 - Is it specified that the inverted search uses the same minimum as the direct search? [Consistency, Spec §Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
