# Navigation Integrity Checklist: MG-2526

**Purpose**: Unit tests for the requirements of linking findings navigation to an immutable revision
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 - Is what the view records about its version (id and token) specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Is it specified that every target carries the version? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the failure for an unknown version, and that nothing is stored, specified? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 - Is "equal target" defined by its parts (track, bars, ticks, sections, cited notes)? [Clarity, Spec §US1]
- [x] CHK005 - Is "stale" defined by a precise comparison? [Clarity, Spec §FR-005, §Clarifications]

## Requirement Consistency

- [x] CHK006 - Is "text unchanged" consistent with naming the version in the view (data, not text)? [Consistency, Spec §FR-006, §Clarifications]

## Acceptance Criteria Quality

- [x] CHK007 - Are the success criteria countable (100%, 2 of 2, 0 bytes, 1 of 1)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK008 - Does the planted fault match the ledger's distinct obligation (head instead of the recorded version)? [Acceptance Criteria, Spec §US2]

## Scenario and Edge Case Coverage

- [x] CHK009 - Are findings outside the song and versions of other branches covered? [Coverage, Spec §Edge Cases]

## Dependencies and Scope

- [x] CHK010 - Is the immutability of saved versions stated as an assumption? [Assumption, Spec §Assumptions]
- [x] CHK011 - Is it stated that no tool, command or screen element is added? [Scope, Spec §FR-007]
