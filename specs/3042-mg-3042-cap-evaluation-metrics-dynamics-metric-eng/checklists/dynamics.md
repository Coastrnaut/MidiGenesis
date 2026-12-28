# Dynamics Report Requirements Checklist: MG-3042

**Purpose**: Check the dynamics report requirements are complete, clear and testable before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality item met; it does not mean work is done.

## Requirement Clarity

- [x] CHK001 - Is the swell rule stated with its threshold, minimum length and what "steady" allows? [Clarity, Spec §FR-003, Clarifications] (met: FR-003 and Clarifications Q2: 16 steps, 3 readings, no step against the direction)
- [x] CHK002 - Are the controllers that count named, and is the per-bar controller reading defined (which value, which bars)? [Clarity, Spec §FR-003] (met: FR-003 and Clarifications Q1: CC7 and CC11, value in force at each bar end)
- [x] CHK003 - Is "both" defined, and how a part with a velocity run and a controller run is reported? [Clarity, Spec §FR-002, Edge Cases] (met: FR-002 fixed: both = one velocity run and one controller run)
- [x] CHK004 - Is the accent step rule stated with its threshold and the "previous note" defined when notes start together? [Ambiguity, Spec §FR-004] (met: FR-004 fixed: per onset, loudest note, 12 steps)
- [x] CHK005 - Are role level and spread defined (weighting, max minus min)? [Clarity, Spec §FR-005] (met: FR-005 and Clarifications Q4: note-weighted, max minus min)

## Requirement Consistency

- [x] CHK006 - Do FR-004 and the plan's data model agree on simultaneous notes (one candidate per onset)? [Consistency, Spec §FR-004, data-model.md] (met: FR-004 now matches data-model.md accent rule)
- [x] CHK007 - Are the planted numbers of User Story 1-3 consistent with the stated rules (each one meets or misses the thresholds as claimed)? [Consistency, Spec §US1-US3] (met: US1-US3 numbers checked against 16 and 12; US3 now states equal note counts)
- [x] CHK008 - Is the cross-role order stated, matching the contract? [Consistency, Spec §FR-005, contracts] (met: FR-005 fixed: score model role order, as in the contract)

## Coverage and Edge Cases

- [x] CHK009 - Are parts with no notes, drum parts, controllers after the last note and a controller with no events defined? [Coverage, Spec §Edge Cases] (open again 2026-12-26 for the outside reader's second look: the Edge Cases line (79) now says '(after the bar of the last note)', which agrees with Clarification Q1 and FR-003, as the closeout read of 2026-12-26 asked; was: met: Edge Cases: no notes, drums, after last note, no controller events (added)) (ticked 2026-12-26: met, outside reader's second look at 00ae157e28, closeout-gate8-reader.md section "Second look": spec.md:79 agrees with 15 and 89)
- [x] CHK010 - Is the case of one role (no cross-role spread to speak of) and one part per role given a result? [Edge Case, Spec §US3] (met: US3 scenario 2 fixed: one role gives spread 0)
- [x] CHK011 - Is a velocity run broken by a bar without notes stated? [Edge Case, Spec §FR-003] (met: FR-003: bars without notes break a velocity run)

## Non-Regression and Boundaries

- [x] CHK012 - Is it stated when the report appears and that the full listing is unchanged? [Completeness, Spec §FR-001, SC-005] (met: FR-001 and SC-005)
- [x] CHK013 - Is it stated that the two song-wide dynamics metrics keep their meaning and that a change to them needs a ruling? [Assumption, Spec §Background, Assumptions] (met: Background and Assumptions)
- [x] CHK014 - Is it stated that the report feeds no CHART, range, score or gate? [Completeness, Spec §FR-001] (met: FR-001)

## Acceptance Criteria Quality

- [x] CHK015 - Is each planted wrong report of FR-006 defined precisely enough to build from the real report? [Measurability, Spec §FR-006] (met: FR-006 fixed: three one-edit wrong reports)
- [x] CHK016 - Does SC-001 name the four planted parts it counts, including the "both" case? [Measurability, Spec §SC-001] (met: SC-001 fixed and US1 scenario 4 added for both)
- [x] CHK017 - Are the song kinds covered stated? [Coverage, Spec §Edge Cases] (met: Edge Cases: project, MGL or MIDI)
