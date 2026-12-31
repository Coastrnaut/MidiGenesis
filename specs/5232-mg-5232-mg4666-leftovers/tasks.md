# Tasks: The leftovers of passed features named in MG-4666 each get an answer

**Input**: Design documents from `/specs/5232-mg-5232-mg4666-leftovers/`

**Prerequisites**: plan.md, spec.md, research.md, contracts/dispositions.md

**Tests**: none; documents only. A box is ticked only from a reviewer's report.

**Format**: `[ID] [P?] [Story?] Description with file path`

## Phase 1: User Story 1 - The reader of a passed spec learns what holds today (P1)

**Goal**: five dispositions and the full list. **Independent test**: quickstart.md.

- [x] T001 [US1] (independent reader: met, C:/GIT/MidiGenesis-tmp/closeout/reads-5232.md, sha256 912f186fdd, read at c480bec1ed; his corrections M3 and M4 are in; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt, for T003 too) The list of places that send several paid requests for one action, in specs/5232-mg-5232-mg4666-leftovers/research.md
- [x] T002 [US1] (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; the owner's answer of 12-30 21:08 for text tasks) The five dispositions with ledger notes and the new id MG-5357, in specs/5232-mg-5232-mg4666-leftovers/contracts/dispositions.md

## Phase 2: Polish

- [x] T003 An outside reader follows specs/5232-mg-5232-mg4666-leftovers/quickstart.md; the report is named here: C:/GIT/MidiGenesis-tmp/closeout/reads-5232.md ("T003 is this report"; "I built no part of it"), sha256 912f186fdd, read at c480bec1ed
- [ ] T004 The lead copies the five ledger notes into .autonomy/ledger.json; MG-3592's own id is MG-5357 (decided 2026-12-29)

## Dependencies

T001 before T002 (its entry for MG-4048 uses the list); T003 before T004.

## Implementation strategy

One story; it joins as a whole.
