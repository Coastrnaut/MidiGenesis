# Phrase Report Requirements Checklist: MG-3027

**Purpose**: Check that the phrase report requirements are complete, clear and testable before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality item met; it does not mean work is done.

## Requirement Completeness

- [ ] CHK001 - Is the phrase rule stated as the exact rule the phrase-length metric uses, not a paraphrase that could drift? [Completeness, Spec §FR-001, FR-003]
- [ ] CHK002 - Is the melody line the report reads named, with its fallback order? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK003 - Are the start, end, duration and rest-before values each defined with a unit and a formula? [Clarity, Spec §FR-002]
- [ ] CHK004 - Is the threshold for "rest" (at least one beat, the beat of which bar) stated? [Clarity, Spec §Background, Edge Cases]
- [ ] CHK005 - Are the cadence kinds that count as a cadence boundary listed, and the ones that do not? [Completeness, Spec §FR-004, FR-005]
- [ ] CHK006 - Is the rest / no-rest decision at a section end defined by a rule a reader can apply by hand? [Clarity, Spec §FR-004]

## Edge Cases

- [ ] CHK007 - Is the last section end (song end) given its own join value? [Edge Case, Spec §Edge Cases]
- [ ] CHK008 - Is the behaviour for a song without sections stated, and consistent with the reading the plan reuses? [Consistency, Spec §Edge Cases, plan.md]
- [ ] CHK009 - Is the empty case (no melody, no notes with length) defined, including what is printed? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 - Is the half-beat gap (under the threshold) covered by a scenario? [Coverage, Spec §US1]
- [ ] CHK011 - Is the case of a cadence that coincides with a rest break defined (one boundary, not two)? [Coverage, Spec §US2]

## Consistency and Non-Regression

- [ ] CHK012 - Is the cadence reading named consistently across Clarifications, FR-004 and Assumptions (no leftover reference to another check)? [Consistency, Spec §Clarifications, FR-004, Assumptions]
- [ ] CHK013 - Is it stated that the full analysis listing and every metric value stay byte-identical? [Completeness, Spec §FR-006, SC-004]
- [ ] CHK014 - Is the boundary between this feature and a cadence-split metric (a ruling item) stated explicitly? [Assumption, Spec §Assumptions, Notes]

## Acceptance Criteria Quality

- [ ] CHK015 - Are the planted songs described with enough detail (bars, sections, rests, cadence) to build them? [Measurability, Spec §US1, US2]
- [ ] CHK016 - Are the three planted wrong reports of FR-007 each defined precisely (what is wrong)? [Measurability, Spec §FR-007]
- [ ] CHK017 - Do SC-001 and SC-002 give exact expected counts and values? [Measurability, Spec §SC-001, SC-002]
- [ ] CHK018 - Are the song kinds the report covers (project, MGL, MIDI) stated? [Coverage, Spec §Clarifications]
