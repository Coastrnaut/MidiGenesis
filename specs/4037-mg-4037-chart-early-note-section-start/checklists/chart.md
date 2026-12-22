# Chart Behaviour Checklist: an early note at a section's first beat (MG-4037)

**Purpose**: Unit tests for the requirements of MG-4037: byte identity, bar membership, refusal text and neighbours
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Is the set of notes that count as early defined by a single rule (own negative `late`, before the section's first tick, written time inside)? [Completeness, Spec §FR-001, Data model]
- [ ] CHK002 Is the bar an early note belongs to stated for both the first and a later section? [Completeness, Spec §FR-001, §FR-003]
- [ ] CHK003 Are the section table and the bar-use remark both named as places that count the note? [Completeness, Spec §FR-001, US1]
- [ ] CHK004 Is the sounding time of an early note in a later section stated (in the end of the previous section)? [Completeness, Spec §FR-002]
- [ ] CHK005 Is the first-section remark's wording, code and frequency given? [Completeness, Spec §FR-003, Clarifications]
- [ ] CHK006 Are derived lanes (LAYER, derive lines) and mutes covered for an early note? [Coverage, Spec §Edge Cases, Clarifications]

## Requirement Clarity

- [ ] CHK007 Is the push amount quantified (percent of a sixteenth, ticks at PPQ 480)? [Clarity, Spec §US1, Assumptions]
- [ ] CHK008 Is the refusal text specified with each field it names (lane, pattern, section, tick, bar range)? [Clarity, Spec §FR-004]
- [ ] CHK009 Is "byte-identical" defined by what is compared (MIDI bytes, section table, remarks or standard error)? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK010 Is the in-section case (an early note across a later bar line of the same section) consistent with byte identity? [Consistency, Spec §Edge Cases, §FR-005]
- [ ] CHK011 Do the clarified derived-copy rule and FR-004 agree on a copy moved further ahead? [Consistency, Clarifications, §FR-004]

## Acceptance Criteria Quality

- [ ] CHK012 Is each success criterion a pass/fail fact (builds, refused, 0 differences)? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK013 Is the planted fault "counted into the previous section" named as one that must fail the tests? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK014 Are the same pitch sounding in the previous section, overlap and zero length covered? [Coverage, Spec §US1-2, §FR-006]
- [ ] CHK015 Are lane bends and section markers named as unchanged? [Coverage, Spec §Edge Cases, §FR-007]
- [ ] CHK016 Are TAKE lanes and locks named, and is their expected behaviour stated? [Coverage, Spec §Edge Cases, §FR-007]
- [ ] CHK017 Is the extract-and-write round trip of an early section stated with its expected result? [Coverage, Spec §FR-007]
- [ ] CHK018 Are lane humanising (`loose`) and the grid view covered? [Edge Case, Spec §Edge Cases, Clarifications]

## Dependencies and Assumptions

- [ ] CHK019 Is the reference for byte identity (which build, which fixtures) named? [Assumption, Spec §FR-005, Plan]
- [ ] CHK020 Is the rule that the lost songs' replies are only read, never written or committed, stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these markers and does not change them.
