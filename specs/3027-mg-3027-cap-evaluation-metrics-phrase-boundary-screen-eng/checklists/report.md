# Phrase Report Requirements Checklist: MG-3027

**Purpose**: Check that the phrase report requirements are complete, clear and testable before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality item met; it does not mean work is done.

## Requirement Completeness

- [x] CHK001 - Is the phrase rule stated as the exact rule the phrase-length metric uses, not a paraphrase that could drift? [Completeness, Spec §FR-001, FR-003] (met: FR-001/FR-003 and Background: the metric's own rule, lengths equal value for value)
- [x] CHK002 - Is the melody line the report reads named, with its fallback order? [Completeness, Spec §FR-001, Clarifications] (met: Clarifications Q1 fixed: Lead, else Theme, else highest mean pitch; source named)
- [x] CHK003 - Are the start, end, duration and rest-before values each defined with a unit and a formula? [Clarity, Spec §FR-002] (met: FR-002 and Clarifications Q5: quarter notes, bar:beat, rest formula)
- [x] CHK004 - Is the threshold for "rest" (at least one beat, the beat of which bar) stated? [Clarity, Spec §Background, Edge Cases] (met: Background fixed: one beat of the bar where the later note starts)
- [x] CHK005 - Are the cadence kinds that count as a cadence boundary listed, and the ones that do not? [Completeness, Spec §FR-004, FR-005] (met: Clarifications Q2 and FR-004/FR-005: PAC, IAC, HC, PC, DC count; none and unknown do not)
- [x] CHK006 - Is the rest / no-rest decision at a section end defined by a rule a reader can apply by hand? [Clarity, Spec §FR-004] (met: FR-004 rewritten: first onset at or after the end starts a phrase or not)

## Edge Cases

- [x] CHK007 - Is the last section end (song end) given its own join value? [Edge Case, Spec §Edge Cases] (met: FR-004 and Edge Cases: song end join)
- [x] CHK008 - Is the behaviour for a song without sections stated, and consistent with the reading the plan reuses? [Consistency, Spec §Edge Cases, plan.md] (met: Edge Cases: 8-bar windows, matching the reused reading in plan.md)
- [x] CHK009 - Is the empty case (no melody, no notes with length) defined, including what is printed? [Edge Case, Spec §Edge Cases] (met: Edge Cases rewritten: shown with source none, note, join none; contract updated)
- [x] CHK010 - Is the half-beat gap (under the threshold) covered by a scenario? [Coverage, Spec §US1] (met: US1 scenario 2: half-beat gap)
- [x] CHK011 - Is the case of a cadence that coincides with a rest break defined (one boundary, not two)? [Coverage, Spec §US2] (met: US2 scenario 2: rest break with the cadence shown on it)

## Consistency and Non-Regression

- [x] CHK012 - Is the cadence reading named consistently across Clarifications, FR-004 and Assumptions (no leftover reference to another check)? [Consistency, Spec §Clarifications, FR-004, Assumptions] (met: Clarifications Q3, FR-004 and Assumptions all name the section-boundary reading; US2 wording fixed)
- [x] CHK013 - Is it stated that the full analysis listing and every metric value stay byte-identical? [Completeness, Spec §FR-006, SC-004] (met: FR-006 and SC-004)
- [x] CHK014 - Is the boundary between this feature and a cadence-split metric (a ruling item) stated explicitly? [Assumption, Spec §Assumptions, Notes] (met: Assumptions and Notes: cadence-split metric needs a ruling, not planned)

## Acceptance Criteria Quality

- [x] CHK015 - Are the planted songs described with enough detail (bars, sections, rests, cadence) to build them? [Measurability, Spec §US1, US2] (met: US1 Independent Test gives positions; US2 gives bars, chords and melody onsets)
- [x] CHK016 - Are the three planted wrong reports of FR-007 each defined precisely (what is wrong)? [Measurability, Spec §FR-007] (met: FR-007 rewritten: three one-edit wrong reports)
- [x] CHK017 - Do SC-001 and SC-002 give exact expected counts and values? [Measurability, Spec §SC-001, SC-002] (met: SC-001 gives 8, 7, 14 and rests 1, 2; SC-002 exactly one no-rest boundary)
- [x] CHK018 - Are the song kinds the report covers (project, MGL, MIDI) stated? [Coverage, Spec §Clarifications] (met: Clarifications Q4: .mgproj, MGL, MIDI)
