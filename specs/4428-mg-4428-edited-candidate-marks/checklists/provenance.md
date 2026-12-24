# Provenance and stored records Checklist: MG-4428

**Purpose**: Judge whether the requirements about who wrote which note, and about stored records, are complete, clear and consistent
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that an independent reader found the requirement well written. It says nothing about the code.

## Requirement Completeness

- [x] CHK001 - Is every way named in which a person edits a kept candidate before applying it? [Completeness, Spec §Background, §FR-002] (reader ae11, 2026-12-23)
- [x] CHK002 - Is it written for each kind of note (changed, added, untouched, left alone, set back) whose it is? [Completeness, Spec §Clarifications, §FR-005] (reader ae11, 2026-12-23)
- [x] CHK003 - Is each place named that tells people who wrote the notes? [Completeness, Spec §FR-005, §FR-008, §Assumptions] (reader ae11, 2026-12-23)
- [x] CHK004 - Is it specified what is recorded, and what is not? [Completeness, Spec §FR-012] (reader ae11, 2026-12-23)

## Requirement Clarity

- [x] CHK005 - Is "changed note" defined well enough to decide about a lock, a loudness and a copied note? [Clarity, Spec §Clarifications, Edge Cases] (reader ae11, 2026-12-23)
- [x] CHK006 - Is the direction of the fault stated plainly, since it was first suspected the other way round? [Clarity, Spec §Background] (reader ae11, 2026-12-23)
- [x] CHK007 - Is it clear why the version names the model even when no note of the model is left? [Clarity, Spec §Clarifications] (reader ae11, 2026-12-23)

## Requirement Consistency

- [x] CHK008 - Do "author unknown" for an unreadable child and "the version still names the model" fit together? [Consistency, Spec §FR-004, §FR-006] (reader ae11, 2026-12-23)
- [x] CHK009 - Is "nothing stored is rewritten" kept without an exception? [Consistency, Spec §FR-009, §FR-010] (reader ae11, 2026-12-23)
- [x] CHK010 - Are both ways of editing held to the same result? [Consistency, Spec §FR-002, Story 1, Story 2] (reader ae11, 2026-12-23)

## Acceptance Criteria Quality

- [x] CHK011 - Can "0 bytes differ" and "0 marks differ" be measured? [Measurability, Spec §SC-004] (reader ae11, 2026-12-23)
- [x] CHK012 - Does each acceptance point name a planted fault? [Acceptance Criteria, Spec §Acceptance of the ledger item] (reader ae11, 2026-12-23)

## Scenario and Edge Case Coverage

- [x] CHK013 - Are undo, redo, restore, a new opening and a discarded parent covered? [Coverage, Spec §FR-007] (reader ae11, 2026-12-23)
- [x] CHK014 - Are a damaged and a malformed record each covered? [Edge Case, Spec §FR-006, §FR-011] (reader ae11, 2026-12-23)
- [x] CHK015 - Is a chain of several edits covered? [Coverage, Spec §Clarifications, Story 1] (reader ae11, 2026-12-23)
- [x] CHK016 - Is it covered what an earlier build shows for a song written by this one? [Coverage, Spec §FR-010, Contract] (reader ae11, 2026-12-23)

## Dependencies & Assumptions

- [x] CHK017 - Is it stated why children kept before this feature stay as they are, and how far that reaches? [Assumption, Spec §Clarifications] (reader ae11, 2026-12-23)
- [x] CHK018 - Is the meeting point with MG-4329 named? [Dependency, Spec §Assumptions] (reader ae11, 2026-12-23)
