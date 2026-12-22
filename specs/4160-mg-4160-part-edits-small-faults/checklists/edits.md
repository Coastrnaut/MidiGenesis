# Requirements Quality Checklist: Part edits small faults (MG-4160)

**Purpose**: Unit tests for the requirements of the fill, rest and rename fixes
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is it specified which PARAMs the fill keeps (fill-engine PARAMs and the track-wide ones) and which it leaves out? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the state of the part after the fill (engine and PARAMs) specified? [Completeness, Spec §FR-001]
- [ ] CHK003 - Are all routes that take a motif replacement named for the rest spelling (command line patch and MCP tool)? [Coverage, Spec §FR-003]

## Requirement Clarity

- [ ] CHK004 - Is "renamed" defined precisely enough to decide when the warning appears (same place, new name absent from the earlier song)? [Clarity, Spec §FR-005]
- [ ] CHK005 - Are the exact wording channel and exit code of the left-out note and the rename warning specified? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK006 - Is the "nothing changes by default" promise consistent across FR-002, FR-004 and FR-006 (fill without left-out PARAMs, default seed keys, committed plans)? [Consistency]
- [ ] CHK007 - Is the stored spelling of a rest consistent between the patch, the stored motif and plan text? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK008 - Can each of SC-001..SC-004 be checked by a byte or text comparison without reading code? [Measurability]

## Scenario and Edge Coverage

- [ ] CHK009 - Are the bad `--seed-keys` value and several left-out PARAMs covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 - Is the privacy/no-provider rule and "the earlier song is never changed" stated? [Non-Functional, Spec §Edge Cases]
