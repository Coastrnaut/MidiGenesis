# Dynamics Report Requirements Checklist: MG-3042

**Purpose**: Check the dynamics report requirements are complete, clear and testable before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality item met; it does not mean work is done.

## Requirement Clarity

- [ ] CHK001 - Is the swell rule stated with its threshold, minimum length and what "steady" allows? [Clarity, Spec §FR-003, Clarifications]
- [ ] CHK002 - Are the controllers that count named, and is the per-bar controller reading defined (which value, which bars)? [Clarity, Spec §FR-003]
- [ ] CHK003 - Is "both" defined, and how a part with a velocity run and a controller run is reported? [Clarity, Spec §FR-002, Edge Cases]
- [ ] CHK004 - Is the accent step rule stated with its threshold and the "previous note" defined when notes start together? [Ambiguity, Spec §FR-004]
- [ ] CHK005 - Are role level and spread defined (weighting, max minus min)? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK006 - Do FR-004 and the plan's data model agree on simultaneous notes (one candidate per onset)? [Consistency, Spec §FR-004, data-model.md]
- [ ] CHK007 - Are the planted numbers of User Story 1-3 consistent with the stated rules (each one meets or misses the thresholds as claimed)? [Consistency, Spec §US1-US3]
- [ ] CHK008 - Is the cross-role order stated, matching the contract? [Consistency, Spec §FR-005, contracts]

## Coverage and Edge Cases

- [ ] CHK009 - Are parts with no notes, drum parts, controllers after the last note and a controller with no events defined? [Coverage, Spec §Edge Cases]
- [ ] CHK010 - Is the case of one role (no cross-role spread to speak of) and one part per role given a result? [Edge Case, Spec §US3]
- [ ] CHK011 - Is a velocity run broken by a bar without notes stated? [Edge Case, Spec §FR-003]

## Non-Regression and Boundaries

- [ ] CHK012 - Is it stated when the report appears and that the full listing is unchanged? [Completeness, Spec §FR-001, SC-005]
- [ ] CHK013 - Is it stated that the two song-wide dynamics metrics keep their meaning and that a change to them needs a ruling? [Assumption, Spec §Background, Assumptions]
- [ ] CHK014 - Is it stated that the report feeds no CHART, range, score or gate? [Completeness, Spec §FR-001]

## Acceptance Criteria Quality

- [ ] CHK015 - Is each planted wrong report of FR-006 defined precisely enough to build from the real report? [Measurability, Spec §FR-006]
- [ ] CHK016 - Does SC-001 name the four planted parts it counts, including the "both" case? [Measurability, Spec §SC-001]
- [ ] CHK017 - Are the song kinds covered stated? [Coverage, Spec §Edge Cases]
