# Contract and Requirements Quality Checklist: Eight-bar source to song

**Purpose**: Unit tests for the requirements of protected copy, role dropout, transitions, diagnosis and the baseline
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item satisfied (not that code is done). Evaluated by the
feature agent on the autonomous run; unmet items were fixed in the spec first.

## Requirement Completeness

- [x] CHK001 - Is "exactly 8 bars" defined for sources with and without sections, including notes running past bar 8? [Completeness, Spec §FR-002]
- [x] CHK002 - Are all refusal codes listed with their triggers, including a transition into the first section? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the tiling rule (bar offset modulo 8, cut at the section end) stated for source tracks and chords? [Completeness, Spec §FR-003, §FR-004]
- [x] CHK004 - Are the generated parts' inputs (lane, parameters, fallback, velocity scaling, substream) named? [Completeness, Spec §FR-005]
- [x] CHK005 - Are every diagnosis code and its trigger defined? [Completeness, Spec §FR-007]
- [x] CHK006 - Are the arm names, order and fields of the comparison defined? [Completeness, Spec §FR-008, §US4]

## Requirement Clarity

- [x] CHK007 - Is "protected" defined precisely (identical apart from the start offset and the section-end cut, still locked)? [Clarity, Spec §FR-004]
- [x] CHK008 - Is "repeat-only" defined by an exact comparison rule? [Clarity, Clarifications]
- [x] CHK009 - Is the transition window quantified (last 4 beats before the boundary)? [Clarity, Spec §FR-006]
- [x] CHK010 - Is it clear which track holds fills and which holds pickups? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK011 - Is the Transitions track excluded from the role check and covered by the scope check only? [Consistency, Spec §FR-007]
- [x] CHK012 - Do the US1 section bars (8+8+16+8+24) sum to the requested 64? [Consistency, Spec §US1]
- [x] CHK013 - Is the role-list rule for source tracks consistent with carries-source? [Consistency, Clarifications, §FR-004]

## Acceptance Criteria Quality

- [x] CHK014 - Can each success criterion be measured from a named log or a count? [Measurability, Spec §SC-001..005]
- [x] CHK015 - Is "no winner" stated as the absence of any winner, rank or score field? [Measurability, Spec §FR-008, §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK016 - Are fills into a section after a drum-less section addressed? [Edge Case, Spec §US3-3]
- [x] CHK017 - Are sections shorter or longer than the 8-bar cycle addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Are engine failures and the resulting silent role addressed? [Exception Flow, Spec §Edge Cases]
- [x] CHK019 - Are the negative cases for every acceptance criterion (truncated, repeat-only, role faults, out-of-scope, protected change, seed search) present? [Coverage, Spec §US1..US4]

## Non-Functional, Dependencies and Assumptions

- [x] CHK020 - Are determinism and the no network/provider/file rule stated? [Non-Functional, Spec §FR-010]
- [x] CHK021 - Is song-engine byte identity after the shared runner a requirement with evidence? [Dependency, Spec §FR-009, §SC-005]
- [x] CHK022 - Are the excluded steps (groove, humanize, orchestration, grammar harmony, odd meter) recorded as assumptions? [Assumption, Spec §Assumptions]
