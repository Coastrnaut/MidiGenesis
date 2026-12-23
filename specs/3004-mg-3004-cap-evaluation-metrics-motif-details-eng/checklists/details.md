# Requirements Quality Checklist: MG-3004 motif details

**Purpose**: Unit tests for the requirements of bar ranges, relatives, the chosen start, pickups and static flags
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 Are the fields every occurrence carries (bars, bar range, position, section, pickup, downbeat bar) all required? [Completeness, Spec §FR-001, §FR-004, §FR-006] (met: FR-001, FR-004, FR-006)
- [x] CHK002 Is every refusal of the chosen start named with its cause? [Completeness, Spec §FR-005] (met: FR-005 names four causes)
- [x] CHK003 Is it stated what a relative records about its difference? [Completeness, Spec §FR-006] (met: FR-006 semitones or changed counts)

## Requirement Clarity

- [x] CHK004 Are the two relative kinds defined so a return can be told apart from a literal place and from "neither"? [Clarity, Spec §FR-002] (met: FR-002 (a), (b), both = neither; US1 scenario 3)
- [x] CHK005 Is "playable" made concrete (the form the loop player accepts)? [Clarity, Spec §FR-001, §Assumptions] (met: FR-001 render --loop-bars form; Assumptions first bullet)
- [x] CHK006 Is the pickup rule defined in terms a reader can apply (bar lines, which notes)? [Clarity, Spec §FR-004] (met: FR-004 after clarification Q2)
- [x] CHK007 Is the format of the chosen start, its default length and its need for a part defined? [Clarity, Spec §FR-003, §Clarifications] (met: FR-003 now states default 4 (fixed in review); Clarifications Q1 needs track)
- [x] CHK008 Is "static" defined? [Clarity, Spec §FR-007] (met: FR-007 one shared pitch)

## Requirement Consistency

- [x] CHK009 Do the US2 scenario numbers (start 1:4.5, bars 1-2 and 3-4, downbeat bars 2 and 4) follow from FR-004? [Consistency, Spec §US2] (met: US2 independent test now places the four later notes in bar 2 (fixed in review); FR-004 gives 1-2, 3-4, downbeats 2 and 4)
- [x] CHK010 Is the precedence between literal places and relatives the same in Edge Cases and FR-002? [Consistency] (met: FR-002 now states the precedence (fixed in review), same as Edge Cases)
- [x] CHK011 Is "existing fields unchanged" stated without promising byte-identical whole output, given that keys are added? [Consistency, Spec §FR-008, §SC-003] (met: FR-008 says fields keep values; plan wording fixed from byte-for-byte (fixed in review))

## Acceptance Criteria Quality

- [x] CHK012 Are the planted wrong reports listed one by one with a count? [Measurability, Spec §FR-009, §SC-002] (met: FR-009 five faults; SC-002 5 of 5)
- [x] CHK013 Is SC-003 tied to named existing tests whose expectations do not change? [Measurability, Spec §SC-003] (met: SC-003 now names both existing tests (fixed in review))

## Scenario and Edge Case Coverage

- [x] CHK014 Are a 0-semitone "relative", overlaps, no sections, metre changes and a too-long chosen figure covered? [Coverage, Spec §Edge Cases] (met: Edge Cases list all five)
- [x] CHK015 Is the "no chosen start" path (report as before) covered by a scenario? [Coverage, Spec §US2] (met: US2 scenario 3)

## Non-Functional and Constraints

- [x] CHK016 Are offline and no-provider rules stated? [Non-Functional, Spec §FR-010] (met: FR-010)
- [x] CHK017 Is it stated that no metric, registry row or CHART reading changes and stored songs read unchanged? [Constraint, Spec §FR-008, §Notes] (met: FR-008 and Notes)
- [x] CHK018 Is the limit on listed relatives stated with what the reader sees when it is reached? [Non-Functional, Spec §FR-002] (met: FR-002 32 with a truncation flag)

## Dependencies and Scope

- [x] CHK019 Are the split proposal and the dependency on MG-1648 and MG-2045 stated? [Scope, Spec §Notes, §Assumptions] (met: Notes split a/b; Assumptions dependencies)

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
