---
description: "Task list for MG-4947: a song with an altered upgrade record is refused before anything in it changes"
---

# Tasks: A song with an altered upgrade record is refused before anything in it changes

**Input**: `specs/4947-mg-4947-altered-steps-refused-first/` (spec.md, plan.md, research.md, data-model.md, contracts/refusal.md, quickstart.md)

**Tests**: required. Plants are patch files outside the repository (quickstart.md), never committed.

**Rule**: the code was written before this list. A task is ticked only from a build or test log, which its line then names.

**Beside a tick**: "gate 32" is run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: backlog.mg_4947.ac01 no. 4290, ac02 no. 2898, ac03 no. 4295 and ac04 no. 4299 Passed. "g34d" is the independent reader's yes in C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand on 2026-12-30.

## Phase 1: Setup

- [x] T001 (gate 32; g34d) Register `backlog.mg_4947.ac01_altered_steps_change_nothing` in `tests/cli/CMakeLists.txt` and `backlog.mg_4947.ac02_studio_refuses_altered_steps` in `tests/qt/CMakeLists.txt`

## Phase 2: Foundational

- [x] T002 (gate 32; g34d) Compare the recorded steps with the program's own up to a given format in one function in `src/workspace_qt/sqlite_store.cpp`: "for a song of format N exactly the program's steps up to N, in order, each with the program's own fingerprint" (FR-001)

## Phase 3: User Story 1 - A person's song survives a refused upgrade (P1, MVP)

**Goal**: the refusal comes before any change. **Independent test**: `ctest -R mg_4947.ac01`

- [ ] T003 [US1] Test `alteredStepsChangeNothing` in `tests/cli/ws_provider/test_mg4909_older_format.cpp`: oldest and newest older format, the refusal's words, the same bytes, no safety copy, and the upgrade works once the record is put right. Plant p1 turns it red
- [ ] T010 [US1] Test `alteredKeepsJournal` in the same file: with the journal of a killed program beside the song, the refused command changes neither file. Plant `4961-p5` turns it red (FR-002)
- [x] T011 (gate 32; g34d) [US1] Compare on a read-only connection before the writing open in `src/workspace_qt/sqlite_store.cpp`, and keep the comparison of T004 as the second guard (FR-002)
- [ ] T012 [US1] Test `unreadableStepsAreDamage` in the same file: the second row of the record is destroyed; the checks and a writing command call the song damaged and never say that the record was changed. Plant p3 turns it red (FR-003)
- [x] T013 (gate 32; g34d) [US1] Report a fault after the first rows of the record in `src/workspace_qt/sqlite_store.cpp` (recordedStepsMatch)
- [x] T004 (gate 32; g34d) [US1] Refuse with `ws.schema.pin` before the safety copy and the first step in `src/workspace_qt/sqlite_store.cpp`, and keep the comparison after the upgrade (FR-001, FR-002, FR-003)

## Phase 4: User Story 2 - The studio refuses such a song in the same way (P1)

**Goal**: the window lets no such song through. **Independent test**: `ctest -R mg_4947.ac02`

- [ ] T005 [US2] Test `oldWithAlteredStepsRefused` in `tests/gui/test_mg4049_damaged_song_guard.cpp`: no song shown, the message, the same bytes and format, no safety copy. Plant p2 turns it red
- [x] T006 (gate 32; g34d) [US2] Make the whole check of an older song before the upgrade in `src/gui/document.cpp` (FR-004)

## Phase 5: Polish

- [x] T007 (text: docs/architecture/README.md:898 and :899; g34d; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) [P] Say in `docs/architecture/README.md` that such a song is refused before anything changes (FR-005)
- [x] T008 (gate 32; g34d) Build the targets of `quickstart.md` and run its test selection green
- [ ] T009 Run the two plants of `quickstart.md` and record the red test of each (SC-003)

## Dependencies

T002 before US1. US2 uses the check of MG-4909 and is independent of T004. T008 before T009.
Parallel: US2 with US1; T007 at any time.

## Implementation strategy

US1 alone already saves the song on the command line; US2 follows in the same join.
