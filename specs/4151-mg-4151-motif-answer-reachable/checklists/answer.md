# Requirements Quality Checklist: Reachable motif answer (MG-4151)

**Purpose**: Unit tests for the requirements of the command, the window control and the refusals
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Completeness

- [ ] CHK001 - Are all inputs of the command (part, source bars, answer bar, interval kind) and their counting named? [Completeness, Spec §FR-001, Assumptions]
- [ ] CHK002 - Is "waiting candidate" defined as stored and listed for approval with the song unchanged? [Clarity, Spec §FR-001, Story 1]
- [ ] CHK003 - Is the report's content (pairs, holds, warning lines) stated for both ways? [Completeness, Spec §FR-002, §FR-003]

## Consistency

- [ ] CHK004 - Do the command and the window give the same report and the same refusals? [Consistency, Spec §FR-003, §FR-004]
- [ ] CHK005 - Are exit codes consistent with the existing part proposals? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK006 - Are the planted song (C4 F4 B4 in C major, +5) and the expected counts stated? [Measurability, Spec §SC-001]
- [ ] CHK007 - Is "the window" bound to one named place and its controls? [Clarity, Assumptions, contracts]

## Coverage

- [ ] CHK008 - Are every lock kind over the answer bars and a locked part covered? [Coverage, Spec §FR-004, Story 3]
- [ ] CHK009 - Are overlap, range, diatonic and usage edge cases covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 - Are keyboard reach and names of the new controls required? [Accessibility, Spec §FR-005]
- [ ] CHK011 - Is the dry run defined (report, nothing stored)? [Coverage, Story 1 scenario 2]
