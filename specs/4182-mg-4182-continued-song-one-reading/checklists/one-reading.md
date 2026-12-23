# One-reading join Checklist: continued song, one reading (MG-4182)

**Purpose**: Unit tests for the requirements of the seam rule (MG-4182)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement quality met, not that code is done.

## Requirement Clarity

- [x] CHK001 - Is "clean" defined by one named path (the export of the whole chart part, as `midi-export` does) and the named rules, rather than by the reader alone? [Clarity, Spec §FR-002]
- [x] CHK002 - Are the outcomes for every combination of readings (one clean, both clean same MIDI, both clean different MIDI, none) stated without overlap? [Completeness, Spec §FR-003]
- [x] CHK003 - Is "number at the seam" defined (a digit on both sides) and its condition (the joined value is allowed) tied to a check? [Clarity, Spec §FR-004]

## Scenario and Edge Case Coverage

- [x] CHK004 - Is the order of decisions for more than two pieces stated (earlier seams as decided, later as sent) with a final whole-text check? [Coverage, Spec §FR-005]
- [x] CHK005 - Is the bar rule for drum grid patterns stated with both what passes (BAR inside the grid's bars) and what is still held (a gap beyond the grid, a repeat, a step back)? [Edge Case, Spec §FR-007]
- [x] CHK006 - Is the case of an unknown dialect stated (not read, held as today)? [Edge Case, Spec §Acceptance US1-5]

## Completeness of Records and Safety

- [x] CHK007 - Are the record fields (reading, reason, 60 characters on each side, joined inside a line) and the status group named? [Completeness, Spec §FR-006]
- [x] CHK008 - Are no resend, raw replies kept and already-filed songs unchanged stated as requirements, not only as assumptions? [Completeness, Spec §FR-008]

## Acceptance Criteria Quality

- [x] CHK009 - Is the damage test measurable: kinds of damage, sizes (1 to 40 characters), what is reported, what fails it, and the 10 per cent threshold with its action? [Measurability, Spec §FR-009]
- [x] CHK010 - Do the test requirements limit fixtures to made-up songs, with no text from real streams? [Assumption, Gap]
