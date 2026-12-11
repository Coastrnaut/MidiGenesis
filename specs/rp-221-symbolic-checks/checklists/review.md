# Review Checklist: Symbolic checks (RP-221)

**Purpose**: Unit tests for the requirements text (outcome blindness, renderer independence, planted pass/fail,
executor binding, pre-run commit)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item. Evaluated by the research agent at the research
lead's request (autonomous run); fixes made to the spec are noted.

## Requirement Completeness

- [x] CHK001 Is every check named with level, rule and declared input? [Completeness, Spec §Clarifications, §FR-009]
- [x] CHK002 Does every check require one planted pass and one planted fail? [Completeness, Spec §FR-003, §SC-001]
- [x] CHK003 Is overlap with registered entries (E07, E49, lock tests) required per check? [Completeness, Spec §FR-009]
- [x] CHK004 Is the mapping of executor output to pass / fail required in each binding? [Gap, Spec §FR-006] (fixed)

## Requirement Clarity

- [x] CHK005 Is "renderer-independent" made concrete (symbolic or event-level; no audio input)? [Clarity, Spec §FR-002]
- [x] CHK006 Are fixture definitions required to be exact (ticks, pitches, velocities, channels)? [Clarity, Spec §Clarifications]
- [x] CHK007 Is "valid" defined as both planted cases labelled correctly? [Clarity, Spec §FR-003, US2]

## Requirement Consistency

- [x] CHK008 Do the labels match between stories, FR-005 and the data model? [Consistency]
- [x] CHK009 Is the order "bind, then commit, then run" consistent with "list committed before the run"? [Consistency, Spec §FR-004, §FR-010] (fixed)

## Scenario and Edge Case Coverage

- [x] CHK010 Are undeclared inputs labelled `not_applicable`? [Edge Case, Spec §Edge Cases]
- [x] CHK011 Is a check without an executor covered? [Edge Case, US2 scenario 3]
- [x] CHK012 Are sealed or held-out songs excluded and builds or lanes kept apart? [Coverage, Spec §Edge Cases]

## Dependencies, Blindness and Claims

- [x] CHK013 Are T6 and the released binaries named as dependencies? [Dependency, Spec §Assumptions, §FR-010]
- [x] CHK014 Is outcome blindness and holdout pruning stated? [Clarity, Spec §FR-008]
- [x] CHK015 Are thresholds limited to those fixed in the list or frozen elsewhere? [Clarity, Spec §Edge Cases]
- [x] CHK016 Are quality claims and pooling excluded? [Completeness, Spec §FR-007, §SC-004]

## Notes

- Fixes: CHK004 added the output mapping to FR-006; CHK009 added FR-010. 16/16 ticked on 2026-12-10.
