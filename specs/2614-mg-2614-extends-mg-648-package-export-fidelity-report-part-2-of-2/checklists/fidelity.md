# Fidelity Requirements Quality Checklist: MG-2614

**Purpose**: Unit tests for the requirements of the per-format block, counts, drop report completeness and planted faults
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; not that code is done.

## Completeness
- [x] CHK001 - Are the three formats and their order named? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all fields of a format entry listed, with the six loss categories? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the meaning of "all three onsets/durations parsed back" tied to named formats? [Completeness, Assumptions]
- [x] CHK004 - Is a planted fault named for each of the five tests? [Completeness, Clarifications]

## Clarity
- [x] CHK005 - Is note matching quantified (1/32 note, nearest start, same pitch and part)? [Clarity, Spec §FR-003]
- [x] CHK006 - Is "emitted overlap incidence" defined as a count in the read-back file? [Clarity, Spec §FR-004]
- [x] CHK007 - Is "complete drop report" defined as a checkable rule? [Clarity, Spec §FR-008]
- [x] CHK008 - Is the counting of articulation for MIDI (not carried) stated? [Clarity, Spec §FR-003]

## Consistency
- [x] CHK009 - Is the always-written block consistent with "MIDI bytes never change" and the golden note? [Consistency, Spec §FR-006, Assumptions]
- [x] CHK010 - Is the relation to MG-2991's opt-in report stated without overlap? [Consistency, Clarifications]

## Acceptance and Coverage
- [x] CHK011 - Are the success criteria countable? [Measurability, Spec §SC-001..SC-004]
- [x] CHK012 - Are no-score, empty-track, exclude-muted and unreadable-file cases addressed? [Edge Case, Spec Edge Cases]
- [x] CHK013 - Is the visible import diagnosis named by its report keys? [Completeness, Spec Story 3]
- [x] CHK014 - Is the dynamics proof's planted state (velocities "dropped") stated? [Acceptance, Spec Story 2]
