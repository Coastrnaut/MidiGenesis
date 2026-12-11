# Review Checklist: T1 and T2 reports from released files (RP-210)

**Purpose**: Unit tests for the requirements text (pre-registration, file trace, labels, outcome-blindness, RT)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item. Evaluated by the research agent at the research
lead's request (autonomous run); fixes made to the spec are noted.

## Requirement Completeness

- [x] CHK001 Are the per-study rule elements (unit, pairing, outcome, estimands, interval, decision rules, exclusions, event classes) all required in the plan? [Completeness, Spec §US1, §FR-001]
- [x] CHK002 Is the timing of the plan's hash (before any released file is opened) required? [Completeness, Spec §US1 AS3, §SC-001]
- [x] CHK003 Are the analysis code and its synthetic-only check required before T6? [Completeness, Spec §FR-012]
- [x] CHK004 Is the handling of the earlier T1 working note specified? [Gap, Spec §FR-006] (fixed: differences listed, note read only after T6)

## Requirement Clarity

- [x] CHK005 Is "released file" defined, including what happens when a file is not released? [Clarity, Spec §Clarifications, §FR-005]
- [x] CHK006 Are the lane labels given verbatim for each study? [Clarity, Spec §US2 AS2, §FR-004]
- [x] CHK007 Is the RT reviewer and the RT list defined? [Clarity, Spec §FR-009] (fixed: RT-1..RT-10 fixed in the plan)
- [x] CHK008 Is the source rule for every analysis rule defined, including the no-ruling case? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK009 Is the T1 interval (method 10 primary, method 8 sensitivity, z = 1.644854) consistent with the protocol and RP-208? [Consistency, Spec §FR-006]
- [x] CHK010 Is the T2 bootstrap rule consistent between the Clarifications and FR-007? [Consistency]
- [x] CHK011 Is scope disjoint from RP-207 (T1b, RR, O, P3, P5, P2)? [Consistency, Spec §Context]

## Acceptance Criteria Quality

- [x] CHK012 Are SC-001..SC-004 countable from the plan and report files? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [x] CHK013 Are seed-half cuts, attempt-2 reruns, cap and time stops, 0-loop songs, incomplete blocks and sha mismatches addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Is the missing T2 field map handled before any result.json is opened? [Dependency, Spec §Edge Cases, §FR-011]

## Outcome-blindness and Safety

- [x] CHK015 Are forbidden reads now (run files, result values, rulings file, holdout) and forbidden actions named? [Coverage, Spec §FR-010]
- [x] CHK016 Are pooling and quality or listening claims excluded? [Coverage, Spec §FR-008, §SC-003]

## Notes

- 16/16 ticked after two spec fixes (CHK004, CHK007).
