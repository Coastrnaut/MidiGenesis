# Tasks: Album slot fields (MG-3826)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/album-slot-fields.md](contracts/album-slot-fields.md)

**Tests**: requested by the ledger (`backlog.mg_3826.ac01_album_slot_fields`). A task is ticked only after it was built and run.

## Phase 1: Setup

- [X] T001 Register program `album_slot_fields_check` and test `backlog.mg_3826.ac01_album_slot_fields` in tests/cli/studio/reports/reports.cmake

## Phase 2: Foundational

- [X] T002 Six optional fields of a track in include/midigenesis/composer/album.h, read and written "only when stated" in src/composer/album.cpp (FR-001, FR-005)
- [X] T003 Value rules in include/midigenesis/composer/album_slots.h and src/composer/album_slots.cpp, called by `validateAlbum`: `brightness` "`dark`, `middle` or `bright`"; `metre` "`N/D`, N 1 to 64 without leading zero, D one of 1, 2, 4, 8, 16, 32, 64"; `form_template` "id of a form template (not an alias)"; `bars` "1 to 2048"; `motif` "name of a motif in the album's bible"; `transform` one of six, "needs `motif`"; error `ws.album.slot_field` (FR-002)

## Phase 3: User Story 1 - Say what a slot needs and see whether the song does it (P1)

**Goal**: a result per stated field. **Independent test**: one song that meets all six fields, one that misses each.

- [X] T004 [US1] Test of each field with a song that meets it and one that misses it, of a slot without a song, a song without pitched notes, without sections, a changing metre and a two-note motif, in tests/cli/studio/reports/album_slot_fields_check.cpp
- [X] T005 [US1] Report `checkSlotFields` and its JSON in src/composer/album_slots.cpp (FR-003, FR-007)
- [X] T006 [US1] Part `slot_fields` and outcome of `album check` in src/cli/studio/studio_album_export.cpp (FR-003, FR-004)
- [X] T007 [US1] Test that adding a song and a new order keep the fields (FR-006), in tests/cli/studio/reports/album_slot_fields_check.cpp

## Phase 4: User Story 2 - Old albums stay as they are (P1)

**Goal**: no change without the fields. **Independent test**: same bytes, same check answer.

- [X] T008 [US2] Test of the bytes of the fixture album and of the check answer without fields, and of an album with some fields, in tests/cli/studio/reports/album_slot_fields_check.cpp (FR-005)

## Phase 5: Polish

- [X] T009 Section in docs/cli/README.md; generated catalogue, reference and interface index in tests/resources/generated/reference/
- [X] T010 Planted fault (a missed field reported as pass) in a temporary build; failing lines in specs/3826-mg-3826-album-slot-fields/evidence/planted.md
- [X] T011 Run the feature test and the album, studio, CLI and MCP suites

## Dependencies

T001 to T003 first, then US1, US2, T009 to T011. No [P]: the stories share the test file.

## Implementation Strategy

US1 is the smallest useful step.
