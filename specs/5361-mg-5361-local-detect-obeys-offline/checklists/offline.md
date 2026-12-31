# Offline Checklist: Looking for a local model obeys Offline (MG-5361)

**Purpose**: Unit tests for the requirements: is the promise of Offline, and what the person reads, written completely and honestly?
**Created**: 2026-12-30
**Feature**: [spec.md](../spec.md)

The boxes belong to a reader who didn't write the spec. `[x]` means the requirement is written well, not that the code is done.

## Requirement Completeness

- [x] CHK001 Are all ways that start a look from the settings page named? [Completeness, Spec §FR-001]
- [x] CHK002 Is it defined what happens to a look that is already running when Offline is chosen? [Completeness, Spec §FR-002]
- [x] CHK003 Is reading a stored key covered, not only the connection? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 Is "Offline" defined for a mode that was never chosen and for a lost mode? [Clarity, Spec §Edge Cases, §FR-006]
- [x] CHK005 Is it clear which older decision this feature changes and which it keeps? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK006 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d) Do FR-003 and FR-002 agree about what a stopped look may claim? [Consistency, Spec §FR-002, §FR-003]
- [x] CHK007 Do the tooltip and guide requirements agree with the behaviour that stays for Connect AI and Compose with AI? [Consistency, Spec §FR-007, §Assumptions]

## Acceptance Criteria Quality

- [x] CHK008 Can each success criterion be decided by counting? [Measurability, Spec §SC-001..SC-004]

## Scenario Coverage

- [x] CHK009 Are the unchanged modes covered by a scenario of their own? [Coverage, Spec §User Story 2]
- [x] CHK010 Is the way back (leaving Offline, then looking again) defined? [Coverage, Spec §User Story 2, §Assumptions]
