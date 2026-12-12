# Contract and Requirements Quality Checklist: 7/8 2+2+3 through additiveMeter

**Purpose**: Unit tests for the requirements of the additive drum unit, the accent groove and the meter-mismatch refusal
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item satisfied (not that code is done). Evaluated by the
feature agent on the autonomous run; unmet items were fixed in the spec first.

## Requirement Completeness

- [x] CHK001 - Are the pitch, velocity and duration of every hit type (kick, snare, hat) specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the placement rule for the snare stated for any grouping, not only 2+2+3? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK003 - Are all refusal codes listed with their triggers (mismatch, bad groups, bad unit, bad span, bad accent)? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK004 - Is the output order of the pattern defined? [Completeness, Spec §FR-001]
- [x] CHK005 - Is the accent amount range and default specified? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK006 - Is "groups do not fill the bar" defined as an exact equality of groups x unit and the bar length? [Clarity, Spec §FR-002]
- [x] CHK007 - Is "group start" defined relative to each bar (not to the song start)? [Clarity, Spec §FR-003, §US2]
- [x] CHK008 - Is "no implicit 4/4 fallback" stated as zero output on refusal? [Clarity, Spec §FR-002, §SC-002]

## Requirement Consistency

- [x] CHK009 - Do the hand fixture ticks in US1 agree with FR-001 placement rules at 480 PPQ? [Consistency, Spec §US1, §FR-001]
- [x] CHK010 - Do the accent counts in SC-003 (6 of 14) agree with the US2 fixture? [Consistency, Spec §SC-003, §US2]
- [x] CHK011 - Is the meter check of the accent groove consistent with the clarification limiting it to bars that hold notes? [Consistency, Spec §FR-003, Clarifications]

## Acceptance Criteria Quality

- [x] CHK012 - Can every success criterion be measured from a named log? [Measurability, Spec §SC-001..004]
- [x] CHK013 - Is the loop-duration criterion quantified (bars x 1680 ticks)? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are mixed-meter requests (7/8 then 4/4) addressed? [Coverage, Spec §US1-5]
- [x] CHK015 - Are velocity clamping and off-grid notes addressed for the groove? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is the unchanged behaviour of existing drum styles a stated requirement with evidence? [Coverage, Spec §FR-004, §SC-004]

## Dependencies and Assumptions

- [x] CHK017 - Is the reliance on the existing additiveMeter helper and its error code documented? [Dependency, Spec §US1-4, Audit]
- [x] CHK018 - Is the out-of-scope status of preset integration and listening recorded? [Assumption, Spec §Assumptions, Input]
