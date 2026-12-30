---
description: "Task list for MG-5336: the sound device check can be started by a person"
---

# Tasks: The sound device check can be started by a person

**Input**: `specs/5336-mg-5336-device-check-reachable/`. **Tests**: required and first.
**Rule**: a task is ticked only from a build or test log, which its line then names.

## Phase 1: User Story 1 - The check and its report (P1, MVP)

**Goal**: a person starts the check and reads the result. **Independent test**: test_instrument_preview with a planted missing device. No setup or
foundation is needed.

- [ ] T001 [US1] Button and report exist, have spoken names, and say why the check wasn't done in `tests/gui/test_instrument_preview.cpp` (FR-001, FR-004, FR-005); red at the commit of the tests
- [ ] T002 [US1] Let the player's device be looked up by a replaceable function, and give it to the check, in `include/midigenesis/qt/playback.h` and `src/qt/playback.cpp` (FR-006)
- [ ] T003 [US1] Button, report words, announcement and refusals in `src/gui/instrument_preview.h` and `src/gui/instrument_preview.cpp` (FR-001 to FR-005)
- [ ] T004 [US1] Planted missing device, and the words of each result, in `tests/gui/test_instrument_preview.cpp` (FR-002, FR-003, FR-005)

## Phase 2: User Story 2 - Play without a device (P1)

**Goal**: Play still gives the reason. **Independent test**: test_instrument_preview, slot playWithoutADeviceSaysSo.

- [ ] T005 [US2] Play and Preview instrument with a planted missing device in `tests/gui/test_instrument_preview.cpp` (FR-006)

## Phase 3: Polish

- [ ] T006 [P] List the two controls in `tools/repo_check/data/ux/capability-map.md` and describe the check in `docs/guides/professional.md`
- [ ] T007 Build and run the test selection of `quickstart.md` green

## Dependencies

T001 first (red); T002, then T003, then T004 and T005 (same file); T006 at any time; T007 last.
