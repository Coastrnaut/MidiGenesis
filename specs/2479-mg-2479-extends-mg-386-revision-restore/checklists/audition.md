# Audition Requirements Checklist: MG-2479

**Purpose**: Requirements quality for read-only browse and audition
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Is every piece of state that browsing must leave unchanged listed (song, head, branch, undo, position, store)? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the content of the audition label specified (branch, number, time, current-version wording)? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the behaviour when the head moves during an audition defined? [Coverage, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK004 - Is "playback position" defined as a concrete value that can be compared? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is "nothing written" defined as a measurable store property? [Clarity, Spec §SC-001, Gap]

## Requirement Consistency

- [x] CHK006 - Do FR-003 and the edge case about a new commit agree on which head the audition returns to? [Consistency]
- [x] CHK007 - Is the statement that an audition is not a competing mutable score consistent with the Studio 2.0 rule? [Consistency, Plan §Constitution Check]

## Acceptance Criteria Quality

- [x] CHK008 - Does each planted copy name the oracle that must reject it? [Measurability, Spec §FR-005]
- [x] CHK009 - Are the refusal error codes for an unknown version named? [Measurability, Spec §FR-004]

## Dependencies & Boundaries

- [x] CHK010 - Is the split boundary (library versus history window and transport) stated so the library part is testable alone? [Spec §FR-006]
