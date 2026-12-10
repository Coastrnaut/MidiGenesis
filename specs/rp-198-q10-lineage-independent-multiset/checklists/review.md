# Review Checklist: Q10 lineage and independent multiset (RP-198)

**Purpose**: Unit tests for the requirements text of RP-198 (rule decidability, case coverage, no-go, design listing,
independence) before tasks and implement.
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirements-quality item met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Are all five origins and the `unattributed` status required with their qualifying status? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the Q10 rule required to include the multiset comparison with multiplicity and the sidecar agreement? [Completeness, Spec §FR-001]
- [x] CHK003 - Are all three cause classes required with their decision facts? [Completeness, Spec §FR-002]
- [x] CHK004 - Is the precedence for mixed failures stated? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK005 - Are the case sources (b85r6 13, R7 7 with variants, b108 (a)-(c), label swap) all required? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK006 - Is "model-caused" defined so that route or exporter defects are classified without judgement? [Clarity, Spec §Assumptions, Clarifications]
- [x] CHK007 - Is the line between instrument-caused and ambiguous stated as an observable fact (wire `result` proof)? [Clarity, Spec §FR-002]
- [x] CHK008 - Is the mapping from b85r6's six-class names to the design's origins stated? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK009 - Is the same rule text required for both arms, with P+ limited to two origins? [Consistency, Spec §FR-001, §Edge Cases]
- [x] CHK010 - Do the no-go and sensitivity counting rules agree with design v6.5 §7 (primary keeps Q = 0; instrument-excluded estimate is a sensitivity)? [Consistency, Spec §FR-002, §FR-005]

## Acceptance Criteria Quality

- [x] CHK011 - Is "the checker report gives the expected class each time" measurable row by row, including variants? [Measurability, Spec §SC-001, §SC-005]
- [x] CHK012 - Are owed receipts (checker report, RT PASS) stated as blocked, not as met? [Acceptance Criteria, Spec §SC-005, §SC-006]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are superseded notes, duplicated identical notes, causal-source conflicts and mock answers covered? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is the no-go scenario covered with one planted failing and one passing dry-run report? [Coverage, Spec §FR-005, US3]
- [x] CHK015 - Does each cause class require at least two cases? [Coverage, Spec §SC-002]

## Dependencies, Independence and Non-Functional

- [x] CHK016 - Is the design listing requirement met by quoting, without editing the design files? [Dependency, Spec §FR-006]
- [x] CHK017 - Is the input-file (not ledger-edge) relationship to MG-1149 and MG-1134 stated? [Dependency, Spec §Input, §FR-007]
- [x] CHK018 - Are outcome-blindness, zero spend and no product change required? [Non-Functional, Spec §FR-008]
- [x] CHK019 - Is the RT reviewer required to be a non-writer? [Dependency, Spec §SC-006]

## Notes

- Evaluated by the writer at the research lead's request; unmet items are fixed in the spec or plan before ticking.
