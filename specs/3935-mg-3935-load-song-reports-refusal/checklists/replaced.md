# Replaced Checklist: Import, Open, Compose and New say so when the song was not replaced

**Purpose**: Requirements quality of the refusal texts, the kept song and the failed store
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written. It says nothing about the implementation.

## Requirement Completeness

- [ ] CHK001 Are all commands that replace the song listed, and those that are not meant excluded by name? [Completeness, Spec §Context, §Assumptions]
- [ ] CHK002 Is everything listed that must stay unchanged after a refusal? [Completeness, Spec §FR-002]
- [ ] CHK003 Are the parts of the refusal text listed: what happened, the lock, the state of the song, the ways on? [Completeness, Spec §FR-003]
- [ ] CHK004 Are the beginning and the end of the time in which a composed song is kept defined? [Completeness, Spec §FR-006]
- [ ] CHK005 Is it specified what happens to the kept song when another composition is cancelled or fails? [Gap]

## Requirement Clarity

- [ ] CHK006 Is "replaced" defined for a song folder and for a classic song? [Clarity, Spec §Key Entities]
- [ ] CHK007 Is the difference between "not replaced" and "not stored" clear enough to choose one text for each answer? [Clarity, Spec §FR-003, §FR-004]
- [ ] CHK008 Is "exactly that song" stated so that it can be compared? [Clarity, Spec §FR-007, §SC-004]

## Requirement Consistency

- [ ] CHK009 Do the clarification on dismissing the notice and FR-006 agree? [Consistency, Spec §Clarifications, §FR-006]
- [ ] CHK010 Does the exception for the classic window agree with FR-006 and with the refusal text of story 1? [Conflict, Spec §FR-006, §US1]
- [ ] CHK011 Do the rules for waiting edits agree with MG-3934, without telling one refusal twice in contradiction? [Consistency, Spec §Edge Cases]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are the answers other than a lock (another writer, read only, failed store) each given a requirement? [Coverage, Spec §FR-003, §FR-004]
- [ ] CHK013 Is a new song that equals the one on screen addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is a second refusal of the kept song addressed? [Coverage, Spec §US2]
- [ ] CHK015 Is the unchanged behaviour of classic songs and of folders without locks stated as a requirement? [Coverage, Spec §FR-009]

## Non-Functional Requirements

- [ ] CHK016 Are keyboard use and screen readers covered for the texts and for the kept song? [Accessibility, Spec §FR-006, §FR-010]
- [ ] CHK017 Is it stated that using a kept song sends nothing and costs nothing? [Gap, Privacy]

## Acceptance Criteria Quality

- [ ] CHK018 Does each acceptance point of the ledger have a success criterion or a requirement that can be counted? [Traceability, Spec §SC-001 to §SC-005]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
