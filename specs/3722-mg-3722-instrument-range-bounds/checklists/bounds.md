# Bounds and Readers Requirements Quality Checklist: instrument range bounds and role mapping

**Purpose**: Unit tests for the requirements of the program-based range bounds (completeness, clarity, consistency)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied, not that code is done. Reviewed in the
autonomous run at the lead's request; the spec was fixed where an item failed (SC-002 names cli.target_lanes; edge case
for out-of-range programs).

## Requirement Completeness

- [x] CHK001 - Does every General MIDI program 0..127 fall in exactly one row of the bounds table? [Completeness, Spec §FR-002]
- [x] CHK002 - Does every bound row name a source (AC-1)? [Completeness, Spec §Bounds]
- [x] CHK003 - Are the owner's named bounds (bass 23-67, guitar 35-88, industrial lead 91, synth bass open, pads open, piano unchanged) all present? [Completeness, Spec §Bounds]
- [x] CHK004 - Are winds and brass given per program rather than one pair? [Completeness, Spec §Bounds]
- [x] CHK005 - Is every reader whose output changes listed, and every unchanged reader given a reason (AC-2)? [Completeness, Spec §Readers]
- [x] CHK006 - Is the place for moved-golden version notes defined? [Completeness, Spec §FR-006, §Readers]
- [x] CHK007 - Is the census output (fields, read-only, exit codes) specified? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK008 - Is "open" defined as every MIDI pitch in range? [Clarity, Spec §FR-002]
- [x] CHK009 - Is "industrial lead guitar" defined for both charts and exported MIDI? [Clarity, Spec §Clarifications]
- [x] CHK010 - Is the role-word-to-family agreement mapping defined, including "other" and drums? [Clarity, Spec §FR-004]
- [x] CHK011 - Is the margin threshold for a role diagnostic quantified (12 semitones)? [Clarity, Spec §FR-004]
- [x] CHK012 - Are pitches stated as sounding MIDI numbers with middle C = 60? [Clarity, Spec §Bounds, §Assumptions]

## Requirement Consistency

- [x] CHK013 - Is "piano unchanged" consistent with the keyboard row (catalogue values kept for 0-7)? [Consistency, Spec §Bounds]
- [x] CHK014 - Are the program-over-role rule and the rules-file program override consistent? [Consistency, Spec §FR-001, §Clarifications]
- [x] CHK015 - Is ignoring tunings consistent with the bass and guitar lows (below every drop tuning)? [Consistency, Spec §Clarifications]
- [x] CHK016 - Is AC-4 (no winds bounds on non-wind lanes) implied by FR-001 and tested in User Story 2? [Consistency, Spec §FR-001, §User Story 2]

## Scenario and Edge Case Coverage

- [x] CHK017 - Are bound edges (in at the bound, out one past) specified for each named family? [Edge Case, Spec §User Story 1]
- [x] CHK018 - Are empty lanes, drum lanes, program 0 and rules overrides addressed? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK019 - Are SC-001..SC-004 each checkable by a named test or the named rerun report? [Measurability, Spec §SC]
- [x] CHK020 - Is the census restricted to counts (no titles, paths or per-title rows)? [Assumption, Spec §SC-003, §Assumptions]

## Dependencies and Assumptions

- [x] CHK021 - Is the interaction with MG-3721 (same bounds for parent and child) stated or implied? [Dependency, Spec §Readers]
- [x] CHK022 - Are offline, deterministic, Qt-free and write-nothing constraints stated for the new command? [Assumption, Spec §FR-005, §Assumptions]
