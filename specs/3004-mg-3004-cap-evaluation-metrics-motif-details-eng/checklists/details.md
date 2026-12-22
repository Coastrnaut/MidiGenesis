# Requirements Quality Checklist: MG-3004 motif details

**Purpose**: Unit tests for the requirements of bar ranges, relatives, the chosen start, pickups and static flags
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 Are the fields every occurrence carries (bars, bar range, position, section, pickup, downbeat bar) all required? [Completeness, Spec §FR-001, §FR-004, §FR-006]
- [ ] CHK002 Is every refusal of the chosen start named with its cause? [Completeness, Spec §FR-005]
- [ ] CHK003 Is it stated what a relative records about its difference? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK004 Are the two relative kinds defined so a return can be told apart from a literal place and from "neither"? [Clarity, Spec §FR-002]
- [ ] CHK005 Is "playable" made concrete (the form the loop player accepts)? [Clarity, Spec §FR-001, §Assumptions]
- [ ] CHK006 Is the pickup rule defined in terms a reader can apply (bar lines, which notes)? [Clarity, Spec §FR-004]
- [ ] CHK007 Is the format of the chosen start, its default length and its need for a part defined? [Clarity, Spec §FR-003, §Clarifications]
- [ ] CHK008 Is "static" defined? [Clarity, Spec §FR-007]

## Requirement Consistency

- [ ] CHK009 Do the US2 scenario numbers (start 1:4.5, bars 1-2 and 3-4, downbeat bars 2 and 4) follow from FR-004? [Consistency, Spec §US2]
- [ ] CHK010 Is the precedence between literal places and relatives the same in Edge Cases and FR-002? [Consistency]
- [ ] CHK011 Is "existing fields unchanged" stated without promising byte-identical whole output, given that keys are added? [Consistency, Spec §FR-008, §SC-003]

## Acceptance Criteria Quality

- [ ] CHK012 Are the planted wrong reports listed one by one with a count? [Measurability, Spec §FR-009, §SC-002]
- [ ] CHK013 Is SC-003 tied to named existing tests whose expectations do not change? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK014 Are a 0-semitone "relative", overlaps, no sections, metre changes and a too-long chosen figure covered? [Coverage, Spec §Edge Cases]
- [ ] CHK015 Is the "no chosen start" path (report as before) covered by a scenario? [Coverage, Spec §US2]

## Non-Functional and Constraints

- [ ] CHK016 Are offline and no-provider rules stated? [Non-Functional, Spec §FR-010]
- [ ] CHK017 Is it stated that no metric, registry row or CHART reading changes and stored songs read unchanged? [Constraint, Spec §FR-008, §Notes]
- [ ] CHK018 Is the limit on listed relatives stated with what the reader sees when it is reached? [Non-Functional, Spec §FR-002]

## Dependencies and Scope

- [ ] CHK019 Are the split proposal and the dependency on MG-1648 and MG-2045 stated? [Scope, Spec §Notes, §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
