# Taken-back Checklist: In a song folder a refused edit is told at once

**Purpose**: Requirements quality of the immediate refusal, the notice for edits taken back, and the edits kept beside a change
without effect
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written. It says nothing about the implementation.

## Requirement Completeness

- [x] CHK001 Is the place where a refused edit is told defined for both kinds of refusal? [Completeness, Spec §FR-001, §FR-003]
  - FR-001: where it was made; FR-003 and FR-008: a notice of the studio.
- [x] CHK002 Is it specified what happens to edits made before and after a refused one? [Completeness, Spec §FR-002]
  - FR-002; the later ones are the subject of SC-001.
- [x] CHK003 Is the content of the notice fully specified: which edits, their names, their order and the reason? [Completeness, Spec §FR-003]
  - FR-003: every edit, undo list name, oldest first, reason in words per kind.
- [x] CHK004 Is a requirement defined for Undo and Redo that the folder itself refuses, apart from edits that wait? [Completeness, Spec §FR-005]
  - FR-005 and the edge case on Undo with no edit waiting.
- [x] CHK005 Is it specified what Undo does when there is nothing to undo, so that it is not taken for a refusal? [Gap]
  - Was missing. Added as an edge case: no notice, not a refusal.

## Requirement Clarity

- [x] CHK006 Is "at once" stated so that it can be measured? [Clarity, Spec §FR-001, §SC-001]
  - SC-001: before the person can make the next edit, with 0 new versions.
- [x] CHK007 Are "refusal" and "failed save" defined so that every answer of the folder is one or the other? [Clarity, Spec §Key Entities]
  - Key Entities: a decision about the edit against a fault of the storage.
- [x] CHK008 Is the greatest length of the list of names a number? [Clarity, Spec §FR-003]
  - FR-003 and Clarifications: 300 characters, then the number left out.

## Requirement Consistency

- [x] CHK009 Do the rule on the save status and the state after an earlier failed save agree? [Conflict, Spec §FR-006]
  - Was open. FR-006 and a new edge case now say that the earlier failure stays shown.
- [x] CHK010 Do FR-001 and the answer on read-only folders agree on what is refused at once and what after the delay? [Consistency, Spec §Clarifications]
  - FR-001 speaks of the lock rule in a folder with the normal delay; the answer speaks of a folder that can only be read, which has no delay. (Note and answer corrected 2026-12-23 after the second reading in rechecks/round3-boxes-n.md, which leaves this box right.)
- [x] CHK011 Is the boundary to loading another song the same in Assumptions and in the acceptance scenarios? [Consistency, Spec §Assumptions]
  - Assumptions give it to MG-3935; no scenario of this spec loads a song.

## Scenario and Edge Case Coverage

- [x] CHK012 Are the cases in which one edit is being stored and others wait covered for all three answers: stored, refused, nothing to change? [Coverage, Spec §FR-007]
  - FR-007 and story 3 (nothing to change), story 2.1 and the first edge case (refused), story 1.2 (stored).
- [x] CHK013 Is a refusal while the window closes addressed? [Edge Case, Spec §Edge Cases]
  - Edge case: the window stays open once, with the notice; the next close leaves.
- [x] CHK014 Is a save that was reported as failed and is confirmed later kept apart from a refusal? [Edge Case, Spec §Edge Cases]
  - Edge case with MG-563: no notice.
- [x] CHK015 Are the requirements for a classic song stated where they differ and where they are the same? [Coverage, Spec §FR-009]
  - FR-009 and story 1.4: same words. A classic song has no waiting edits (Key Entities: folder).

## Non-Functional Requirements

- [x] CHK016 Is it specified that the notice reaches a person who uses a screen reader? [Accessibility, Spec §FR-008]
  - FR-008.
- [x] CHK017 Is it stated that the notice holds no private data beyond what the studio shows? [Privacy, Spec §Assumptions]
  - Assumptions, third point: the names of the edits and the reason. (Opened again and corrected 2026-12-23; right in the second reading of rechecks/round3-boxes-n.md: the assumption covers the reason too; checked against the reasons in autosave.cpp:38-47 and 118-124, none holds a path, a key or anything from outside the song. Not covered: the other notice, "Nothing was undone: ...", FR-005.)

## Acceptance Criteria Quality

- [x] CHK018 Does each planted fault of the ledger entry have a success criterion? [Traceability, Spec §SC-005]
  - SC-005 names the three plants of AC-1, AC-3 and AC-4.

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
