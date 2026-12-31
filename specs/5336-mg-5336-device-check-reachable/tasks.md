---
description: "Task list for MG-5336: the sound device check can be started by a person"
---

# Tasks: The sound device check can be started by a person

**Input**: `specs/5336-mg-5336-device-check-reachable/`. **Tests**: required and first.
**Rule**: a task is ticked only from a build or test log, which its line then names.

## Phase 1: User Story 1 - The check and its report (P1, MVP)

**Goal**: a person starts the check and reads the result. **Independent test**: test_instrument_preview with a planted missing device. No setup or
foundation is needed.

- [x] T001 [US1] (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-494-b.md, sha256 edaf57e0d3; gate 38, run 20261231T112840Z, no. 1880 Passed) Button and report exist, have spoken names, and say why the check wasn't done in `tests/gui/test_instrument_preview.cpp` (FR-001, FR-004, FR-005); red at the commit of the tests (decision 494: judged by the reader's report reads-494-b.md; no red run seen)
- [x] T002 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_instrument_preview no. 1868 Passed) Let the player's device be looked up by a replaceable function, and give it to the check, in `include/midigenesis/qt/playback.h` and `src/qt/playback.cpp` (FR-006)
- [x] T003 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_instrument_preview no. 1868 Passed) Button, report words, announcement and refusals in `src/gui/instrument_preview.h` and `src/gui/instrument_preview.cpp` (FR-001 to FR-005)
- [x] T004 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_instrument_preview no. 1868 Passed) Planted missing device, and the words of each result, in `tests/gui/test_instrument_preview.cpp` (FR-002, FR-003, FR-005)

## Phase 2: User Story 2 - Play without a device (P1)

**Goal**: Play still gives the reason. **Independent test**: test_instrument_preview, slot playWithoutADeviceSaysSo.

- [x] T005 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_instrument_preview no. 1868 Passed) Play and Preview instrument with a planted missing device in `tests/gui/test_instrument_preview.cpp` (FR-006)

## Phase 3: Polish

- [x] T006 [P] (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: capability-map.md:955-956 and professional.md:627) List the two controls in `tools/repo_check/data/ux/capability-map.md` and describe the check in `docs/guides/professional.md`
- [x] T007 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: test_instrument_preview no. 1868 Passed) Build and run the test selection of `quickstart.md` green

## Dependencies

T001 first (red); T002, then T003, then T004 and T005 (same file); T006 at any time; T007 last.
