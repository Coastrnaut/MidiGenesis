# Requirements Quality Checklist: Reachable motif answer (MG-4151)

**Purpose**: Unit tests for the requirements of the command, the window control and the refusals
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Completeness

- [x] CHK001 - Are all inputs of the command (part, source bars, answer bar, interval kind) and their counting named? [Completeness, Spec §FR-001, Assumptions] — Met: FR-001 and Assumptions: 0-based bars, end not included, semitones or steps.
- [x] CHK002 - Is "waiting candidate" defined as stored and listed for approval with the song unchanged? [Clarity, Spec §FR-001, Story 1] — Met: FR-001 and Story 1 scenario 1: stored, listed by studio proposals, head unchanged.
- [x] CHK003 - Is the report's content (pairs, holds, warning lines) stated for both ways? [Completeness, Spec §FR-002, §FR-003] — Met: FR-002 and FR-003 name the pair lines, holds and warning lines.

## Consistency

- [x] CHK004 - Do the command and the window give the same report and the same refusals? [Consistency, Spec §FR-003, §FR-004] — Met: FR-003 "same report text"; FR-004 applies to both ways (Story 3: command line and window).
- [x] CHK005 - Are exit codes consistent with the existing part proposals? [Consistency, Clarifications] — Met: Clarification 2: as studio part alternatives.

## Acceptance Criteria Quality

- [x] CHK006 - Are the planted song (C4 F4 B4 in C major, +5) and the expected counts stated? [Measurability, Spec §SC-001] — Met: Story 1 Independent Test and SC-001.
- [x] CHK007 - Is "the window" bound to one named place and its controls? [Clarity, Assumptions, contracts] — Met: Assumptions and contracts: the Develop idea panel and its five named controls.

## Coverage

- [x] CHK008 - Are every lock kind over the answer bars and a locked part covered? [Coverage, Spec §FR-004, Story 3] — Met: FR-004, Story 3 scenario 2 and research: part lock, locked notes, notes region locks, locked sections.
- [x] CHK009 - Are overlap, range, diatonic and usage edge cases covered? [Edge Case, Spec §Edge Cases] — Met: Edge Cases list all four.
- [x] CHK010 - Are keyboard reach and names of the new controls required? [Accessibility, Spec §FR-005] — Met: FR-005.
- [x] CHK011 - Is the dry run defined (report, nothing stored)? [Coverage, Story 1 scenario 2] — Met: Story 1 scenario 2.
