# Chart Behaviour Checklist: an early note at a section's first beat (MG-4037)

**Purpose**: Unit tests for the requirements of MG-4037: byte identity, bar membership, refusal text and neighbours
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is the set of notes that count as early defined by a single rule (own negative `late`, before the section's first tick, written time inside)? [Completeness, Spec §FR-001, Data model] (met: Data model "early at its section start" and FR-001 state one rule)
- [x] CHK002 Is the bar an early note belongs to stated for both the first and a later section? [Completeness, Spec §FR-001, §FR-003] (met: FR-001 (bar of the written step; bar 1 at the section start) and FR-003 (first section))
- [x] CHK003 Are the section table and the bar-use remark both named as places that count the note? [Completeness, Spec §FR-001, US1] (met: FR-001 names bar use and the section table; US1 scenario 1 names the remark)
- [x] CHK004 Is the sounding time of an early note in a later section stated (in the end of the previous section)? [Completeness, Spec §FR-002] (met: FR-002 and US1 ("at the very end of the first section"))
- [x] CHK005 Is the first-section remark's wording, code and frequency given? [Completeness, Spec §FR-003, Clarifications] (met: FR-003 gives the wording; Clarifications give once per section and lane; Data model gives chart.note.early_start)
- [x] CHK006 Are derived lanes (LAYER, derive lines) and mutes covered for an early note? [Coverage, Spec §Edge Cases, Clarifications] (met: Edge Cases (derived lanes, mutes) and Clarification 1)

## Requirement Clarity

- [x] CHK007 Is the push amount quantified (percent of a sixteenth, ticks at PPQ 480)? [Clarity, Spec §US1, Assumptions] (met: US1 (20% of a sixteenth, 24 ticks) and Assumptions (-50..50))
- [x] CHK008 Is the refusal text specified with each field it names (lane, pattern, section, tick, bar range)? [Clarity, Spec §FR-004] (met: FR-004 gives the full text with lane, pattern, section, tick and bar range)
- [x] CHK009 Is "byte-identical" defined by what is compared (MIDI bytes, section table, remarks or standard error)? [Clarity, Spec §FR-005] (met: FR-005 now names exit code, MIDI bytes and standard error of midi-export (fixed in this review))

## Requirement Consistency

- [x] CHK010 Is the in-section case (an early note across a later bar line of the same section) consistent with byte identity? [Consistency, Spec §Edge Cases, §FR-005] (met: Edge Cases first bullet and Clarification 3 keep the in-section case as today)
- [x] CHK011 Do the clarified derived-copy rule and FR-004 agree on a copy moved further ahead? [Consistency, Clarifications, §FR-004] (met: Clarification 1 and Edge Cases say a copy moved further ahead is refused, as FR-004)

## Acceptance Criteria Quality

- [x] CHK012 Is each success criterion a pass/fail fact (builds, refused, 0 differences)? [Measurability, Spec §SC-001..SC-004] (met: SC-001..SC-004 are build/refuse/0-difference facts)
- [x] CHK013 Is the planted fault "counted into the previous section" named as one that must fail the tests? [Measurability, Spec §SC-004] (met: SC-004)

## Scenario and Edge Case Coverage

- [x] CHK014 Are the same pitch sounding in the previous section, overlap and zero length covered? [Coverage, Spec §US1-2, §FR-006] (met: US1 scenario 2 and FR-006)
- [x] CHK015 Are lane bends and section markers named as unchanged? [Coverage, Spec §Edge Cases, §FR-007] (met: Edge Cases (bends, markers) and FR-007)
- [x] CHK016 Are TAKE lanes and locks named, and is their expected behaviour stated? [Coverage, Spec §Edge Cases, §FR-007] (met: Edge Cases now state TAKE and locks (fixed in this review) and FR-007)
- [x] CHK017 Is the extract-and-write round trip of an early section stated with its expected result? [Coverage, Spec §FR-007] (met: FR-007 now states same MIDI bytes and the note in its own section (fixed in this review))
- [x] CHK018 Are lane humanising (`loose`) and the grid view covered? [Edge Case, Spec §Edge Cases, Clarifications] (met: Edge Cases (loose, grid view) and Clarification 4)

## Dependencies and Assumptions

- [x] CHK019 Is the reference for byte identity (which build, which fixtures) named? [Assumption, Spec §FR-005, Plan] (met: FR-005 now names main 9a930de72b and every chart fixture (fixed in this review))
- [x] CHK020 Is the rule that the lost songs' replies are only read, never written or committed, stated? [Assumption, Spec §Assumptions] (met: Assumptions second bullet)

## Notes

- `/speckit-implement` reads these markers and does not change them.
