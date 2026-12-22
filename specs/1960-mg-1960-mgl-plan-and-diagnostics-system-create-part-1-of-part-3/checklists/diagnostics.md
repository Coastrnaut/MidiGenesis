# Diagnostics Requirements Checklist: Chord-tone-fit alarm

**Purpose**: Requirements quality of the alarm rule, message wording, no-threshold rule, unchanged-bytes rule and the test
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Are all conditions under which the alarm fires listed together in one place? [Completeness, Spec §FR-001, FR-005]
- [ ] CHK002 Is the source of the band edge named (the existing calibrated band), with no other number? [Completeness, Spec §FR-006]
- [ ] CHK003 Is the registry entry for the new code required, with its severity? [Completeness, Spec §FR-007]
- [ ] CHK004 Is the behaviour for a failed compile stated? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK005 Is "above" defined as strict, with the exact-edge case stated? [Clarity, Spec §US2/AC3]
- [ ] CHK006 Is the printed precision and the compared precision of the value defined? [Clarity, Spec §FR-002, Clarifications]
- [ ] CHK007 Are the required words of the message ("advisory", "engine-calibrated", "not a quality target") stated? [Clarity, Spec §FR-003]
- [ ] CHK008 Is the place the note points to (the GENRE statement) defined? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK009 Do the clarification on running only for edges below 1.00 and FR-005 agree? [Consistency, Spec §FR-002, FR-005]
- [ ] CHK010 Is the metric the same one `analyze` reports in every section (spec, plan, research)? [Consistency, Spec §Edge Cases]
- [ ] CHK011 Is the exclusion of phrase-end marking stated consistently with the acceptance's reference to CAP-0410 AC5? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK012 Are the success criteria countable (1 note, 0 notes, 0 differing notes)? [Measurability, Spec §SC-001..003]
- [ ] CHK013 Are both planted faults named, with the expected test outcome? [Measurability, Spec §FR-008, SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK014 Are the no-GENRE, no-band, edge-1.00 and unknown-metric cases each covered by a scenario? [Coverage, Spec §US2]
- [ ] CHK015 Is the unchanged-bytes rule stated for both the alarm and non-alarm cases? [Coverage, Spec §FR-004, SC-003]
- [ ] CHK016 Is the expected effect on existing goldens stated (change only when the ratio is above an edge, reported)? [Assumption, Spec §Assumptions]
