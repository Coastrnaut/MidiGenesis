# Taken-back Checklist: In a song folder a refused edit is told at once

**Purpose**: Requirements quality of the immediate refusal, the notice for edits taken back, and the edits kept beside a change
without effect
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written. It says nothing about the implementation.

## Requirement Completeness

- [ ] CHK001 Is the place where a refused edit is told defined for both kinds of refusal? [Completeness, Spec §FR-001, §FR-003]
- [ ] CHK002 Is it specified what happens to edits made before and after a refused one? [Completeness, Spec §FR-002]
- [ ] CHK003 Is the content of the notice fully specified: which edits, their names, their order and the reason? [Completeness, Spec §FR-003]
- [ ] CHK004 Is a requirement defined for Undo and Redo that the folder itself refuses, apart from edits that wait? [Completeness, Spec §FR-005]
- [ ] CHK005 Is it specified what Undo does when there is nothing to undo, so that it is not taken for a refusal? [Gap]

## Requirement Clarity

- [ ] CHK006 Is "at once" stated so that it can be measured? [Clarity, Spec §FR-001, §SC-001]
- [ ] CHK007 Are "refusal" and "failed save" defined so that every answer of the folder is one or the other? [Clarity, Spec §Key Entities]
- [ ] CHK008 Is the greatest length of the list of names a number? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK009 Do the rule on the save status and the state after an earlier failed save agree? [Conflict, Spec §FR-006]
- [ ] CHK010 Do FR-001 and the answer on read-only folders agree on what is refused at once and what after the delay? [Consistency, Spec §Clarifications]
- [ ] CHK011 Is the boundary to loading another song the same in Assumptions and in the acceptance scenarios? [Consistency, Spec §Assumptions]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are the cases in which one edit is being stored and others wait covered for all three answers: stored, refused, nothing to change? [Coverage, Spec §FR-007]
- [ ] CHK013 Is a refusal while the window closes addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is a save that was reported as failed and is confirmed later kept apart from a refusal? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 Are the requirements for a classic song stated where they differ and where they are the same? [Coverage, Spec §FR-009]

## Non-Functional Requirements

- [ ] CHK016 Is it specified that the notice reaches a person who uses a screen reader? [Accessibility, Spec §FR-008]
- [ ] CHK017 Is it stated that the notice holds no private data beyond what the studio shows? [Privacy, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK018 Does each planted fault of the ledger entry have a success criterion? [Traceability, Spec §SC-005]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
