# Start Screen Requirements Checklist: MG-2575

**Purpose**: Requirements quality for reopening a song outside the recent list
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Is it stated that MG-586's three choices and their order stay unchanged? [Completeness, Spec §Clarifications]
- [x] CHK002 - Are all four path kinds and their words defined? [Completeness, Spec §FR-002]
- [x] CHK003 - Is "send" defined as observable records? [Clarity, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 - Is "playable" defined in testable terms? [Clarity, Spec §Assumptions]
- [x] CHK005 - Is the action count for AC-2 bounded with a number and a start point? [Clarity, Spec §User Story 2]

## Requirement Consistency

- [x] CHK006 - Does SC-001 ("opens") match what the AC-1 test itself can show, given the open happens in the AC-2 test? [Consistency, Spec §SC-001]
- [x] CHK007 - Does User Story 3's order (four ids) agree with FR-001's placement of the new choice? [Consistency]

## Scenario & Edge Coverage

- [x] CHK008 - Are the locked-song and legacy-file cases tied to a requirement or a test? [Coverage, Spec §Edge Cases]
- [x] CHK009 - Is the planted copy for AC-1 defined precisely enough to fail? [Measurability, Spec §FR-006]

## Scope

- [x] CHK010 - Is the tour (AC-4) explicitly excluded with its owner feature? [Scope, Spec §Edge Cases]
