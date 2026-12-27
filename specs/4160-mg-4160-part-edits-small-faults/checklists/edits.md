# Requirements Quality Checklist: Part edits small faults (MG-4160)

**Purpose**: Unit tests for the requirements of the fill, rest and rename fixes
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is it specified which PARAMs the fill keeps (fill-engine PARAMs and the track-wide ones) and which it leaves out? [Completeness, Spec §FR-001] — Met: FR-001 and Edge Cases name fill-engine PARAMs plus density mode and energy entry.
- [x] CHK002 - Is the state of the part after the fill (engine and PARAMs) specified? [Completeness, Spec §FR-001] — Met: FR-001: engine and PARAMs as before; Story 1 scenario 3.
- [x] CHK003 - Are all routes that take a motif replacement named for the rest spelling (command line patch and MCP tool)? [Coverage, Spec §FR-003] — Met: FR-003 names the command line patch and the MCP motif tool.

## Requirement Clarity

- [x] CHK004 - Is "renamed" defined precisely enough to decide when the warning appears (same place, new name absent from the earlier song)? [Clarity, Spec §FR-005] — Met: FR-005 and Edge Cases: same place, new name absent from the earlier song.
- [x] CHK005 - Are the exact wording channel and exit code of the left-out note and the rename warning specified? [Clarity, Clarifications] — Met: Clarifications: stderr note/warning, exit 0; contracts/cli.md gives the wording.

## Requirement Consistency

- [x] CHK006 - Is the "nothing changes by default" promise consistent across FR-002, FR-004 and FR-006 (fill without left-out PARAMs, default seed keys, committed plans)? [Consistency] — Met: FR-002, FR-004 (default name) and FR-006 all keep default output identical.
- [x] CHK007 - Is the stored spelling of a rest consistent between the patch, the stored motif and plan text? [Consistency, Clarifications] — Met: Clarification 3: plan text writes R, the stored motif keeps r.

## Acceptance Criteria Quality

- [x] CHK008 - Can each of SC-001..SC-004 be checked by a byte or text comparison without reading code? [Measurability] — Met: SC-003 sharpened to "same MIDI apart from the part's name"; the others are byte or text checks.

## Scenario and Edge Coverage

- [x] CHK009 - Are the bad `--seed-keys` value and several left-out PARAMs covered? [Edge Case, Spec §Edge Cases] — Met: Edge Cases: bad --seed-keys value is a usage error; several PARAMs each named once.
- [x] CHK010 - Is the privacy/no-provider rule and "the earlier song is never changed" stated? [Non-Functional, Spec §Edge Cases] — Met: Edge Cases: no provider or network; Clarification 2: the base song is never changed.
