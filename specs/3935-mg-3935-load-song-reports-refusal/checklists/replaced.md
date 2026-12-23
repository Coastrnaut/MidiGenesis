# Replaced Checklist: Import, Open, Compose and New say so when the song was not replaced

**Purpose**: Requirements quality of the refusal texts, the kept song and the failed store
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written. It says nothing about the implementation.

## Requirement Completeness

- [x] CHK001 Are all commands that replace the song listed, and those that are not meant excluded by name? [Completeness, Spec §Context, §Assumptions]
  - Context names the five; Assumptions exclude project files and the AI song page.
- [x] CHK002 Is everything listed that must stay unchanged after a refusal? [Completeness, Spec §FR-002]
  - FR-002: screen, version, undo steps, project file, import report.
- [x] CHK003 Are the parts of the refusal text listed: what happened, the lock, the state of the song, the ways on? [Completeness, Spec §FR-003]
  - FR-003 lists all four parts for a lock and the reason in words for the rest.
- [x] CHK004 Are the beginning and the end of the time in which a composed song is kept defined? [Completeness, Spec §FR-006]
  - FR-006: from the refusal until used, another song is composed, or the studio is closed.
- [x] CHK005 Is it specified what happens to the kept song when another composition is cancelled or fails? [Gap]
  - Was missing. Added as an edge case: the first song stays kept.

## Requirement Clarity

- [x] CHK006 Is "replaced" defined for a song folder and for a classic song? [Clarity, Spec §Key Entities]
  - Key Entities, both kinds.
- [x] CHK007 Is the difference between "not replaced" and "not stored" clear enough to choose one text for each answer? [Clarity, Spec §FR-003, §FR-004]
  - FR-003 is for a refusal, FR-004 for a failed store; the two words are defined in MG-3934.
- [x] CHK008 Is "exactly that song" stated so that it can be compared? [Clarity, Spec §FR-007, §SC-004]
  - SC-004: 100% of the notes.

## Requirement Consistency

- [x] CHK009 Do the clarification on dismissing the notice and FR-006 agree? [Consistency, Spec §Clarifications, §FR-006]
  - Both say that dismissing does not drop it.
- [x] CHK010 Does the exception for the classic window agree with FR-006 and with the refusal text of story 1? [Conflict, Spec §FR-006, §US1]
  - FR-006 names the exception; the way on in the classic window is "unlock and compose again" (edge case). Story 1 asks for unlocking or a new folder, which stays true there.
- [x] CHK011 Do the rules for waiting edits agree with MG-3934, without telling one refusal twice in contradiction? [Consistency, Spec §Edge Cases]
  - The notice names the old edits, the command speaks of the new song: two facts, one text each.

## Scenario and Edge Case Coverage

- [x] CHK012 Are the answers other than a lock (another writer, read only, failed store) each given a requirement? [Coverage, Spec §FR-003, §FR-004]
  - FR-003 (any other refusal), FR-004 (failed store), three edge cases.
- [x] CHK013 Is a new song that equals the one on screen addressed? [Edge Case, Spec §Edge Cases]
  - Edge case: success, no new version.
- [x] CHK014 Is a second refusal of the kept song addressed? [Coverage, Spec §US2]
  - Story 2.2.
- [x] CHK015 Is the unchanged behaviour of classic songs and of folders without locks stated as a requirement? [Coverage, Spec §FR-009]
  - FR-009, SC-002.

## Non-Functional Requirements

- [x] CHK016 Are keyboard use and screen readers covered for the texts and for the kept song? [Accessibility, Spec §FR-006, §FR-010]
  - FR-006 (mouse and keyboard), FR-010.
- [x] CHK017 Is it stated that using a kept song sends nothing and costs nothing? [Gap, Privacy]
  - Was missing. FR-007 now says it.

## Acceptance Criteria Quality

- [x] CHK018 Does each acceptance point of the ledger have a success criterion or a requirement that can be counted? [Traceability, Spec §SC-001 to §SC-005]
  - AC-1 = SC-001, AC-2 = SC-002, AC-3 = SC-003, AC-4 = SC-004, AC-5 = FR-005, the plant = SC-005.

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
