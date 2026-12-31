# Provenance and stored records Checklist: MG-4428

**Purpose**: Judge whether the requirements about who wrote which note, and about stored records, are complete, clear and consistent
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that an independent reader found the requirement well written. It says nothing about the code.

## Requirement Completeness

- [x] CHK001 - Is every way named in which a person edits a kept candidate before applying it? [Completeness, Spec §Background, §FR-002] (outside reader, gate 4c review 2026-12-25: met: Background and US2 name Edit as child and candidate export/edit; Assumptions rule out MCP)
- [x] CHK002 - Is it written for each kind of note (changed, added, untouched, left alone, set back) whose it is? [Completeness, Spec §Clarifications, §FR-005] (outside reader, gate 4c review 2026-12-25: met: Clarifications Q1-Q3 and Edge Cases (changed, added, untouched, left alone, set back, removed, copied))
- [x] CHK003 - Is each place named that tells people who wrote the notes? [Completeness, Spec §FR-005, §FR-008, §Assumptions] (outside reader, gate 4c review 2026-12-25: met: Assumptions name the piano roll marks and the export AI mark; FR-005, FR-008)
- [x] CHK004 - Is it specified what is recorded, and what is not? [Completeness, Spec §FR-012] (outside reader, gate 4c review 2026-12-25: met: FR-012 and Key Entities (note numbers and the model label only))

## Requirement Clarity

- [x] CHK005 - Is "changed note" defined well enough to decide about a lock, a loudness and a copied note? [Clarity, Spec §Clarifications, Edge Cases] (outside reader, gate 4c review 2026-12-25: met: Clarifications Q1 (a lock is no change; loudness counts) and Edge Cases (a copy is a new note))
- [x] CHK006 - Is the direction of the fault stated plainly, since it was first suspected the other way round? [Clarity, Spec §Background] (outside reader, gate 4c review 2026-12-25: met: Background, last paragraph)
- [x] CHK007 - Is it clear why the version names the model even when no note of the model is left? [Clarity, Spec §Clarifications] (outside reader, gate 4c review 2026-12-25: met: Clarifications Q4)

## Requirement Consistency

- [x] CHK008 - Do "author unknown" for an unreadable child and "the version still names the model" fit together? [Consistency, Spec §FR-004, §FR-006] (outside reader, gate 4c review 2026-12-25: met: FR-006 and Clarifications Q7 say both)
- [x] CHK009 - Is "nothing stored is rewritten" kept without an exception? [Consistency, Spec §FR-009, §FR-010] (outside reader, gate 4c review 2026-12-25: met: FR-009 and FR-010 with no exception; FR-011 lists a damaged child without rewriting it)
- [x] CHK010 - Are both ways of editing held to the same result? [Consistency, Spec §FR-002, Story 1, Story 2] (outside reader, gate 4c review 2026-12-25: met: FR-002 and US2 AS1 (marks as in story 1))

## Acceptance Criteria Quality

- [x] CHK011 - Can "0 bytes differ" and "0 marks differ" be measured? [Measurability, Spec §SC-004] (outside reader, gate 4c review 2026-12-25: met: SC-004 compares stored bytes and marks before and after)
- [x] CHK012 - Does each acceptance point name a planted fault? [Acceptance Criteria, Spec §Acceptance of the ledger item] (outside reader, gate 4c review 2026-12-25: met: AC-1..AC-5 each name a planted fault)

## Scenario and Edge Case Coverage

- [x] CHK013 - Are undo, redo, restore, a new opening and a discarded parent covered? [Coverage, Spec §FR-007] (outside reader, gate 4c review 2026-12-25: met: FR-007 and Edge Cases)
- [x] CHK014 - Are a damaged and a malformed record each covered? [Edge Case, Spec §FR-006, §FR-011] (outside reader, gate 4c review 2026-12-25: met: FR-006 (cannot be read) and FR-011 (malformed or false numbers))
- [x] CHK015 - Is a chain of several edits covered? [Coverage, Spec §Clarifications, Story 1] (outside reader, gate 4c review 2026-12-25: met: US1 AS2 and Clarifications Q2)
- [x] CHK016 - Is it covered what an earlier build shows for a song written by this one? [Coverage, Spec §FR-010, Contract] (independent reader, C:/GIT/MidiGenesis-tmp/closeout/reads-g31.md, sha256 236ff62cc7, read at 786db0593f: spec.md FR-010 and contracts/edited-candidate.md now say it. Earlier: outside reader, gate 4c review 2026-12-25: not met: FR-010 covers the version record, but what an earlier build shows for a kept child that carries the new edit note (an unknown field) is not stated in spec.md or contracts/edited-candidate.md)

## Dependencies & Assumptions

- [x] CHK017 - Is it stated why children kept before this feature stay as they are, and how far that reaches? [Assumption, Spec §Clarifications] (outside reader, gate 4c review 2026-12-25: met: Clarifications Q8 (applied and shown as before; no released or main build can keep one))
- [x] CHK018 - Is the meeting point with MG-4329 named? [Dependency, Spec §Assumptions] (outside reader, gate 4c review 2026-12-25: met: Assumptions, last line)
