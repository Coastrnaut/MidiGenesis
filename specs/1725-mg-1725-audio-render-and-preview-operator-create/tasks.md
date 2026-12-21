# Tasks: Studio export renders the audio of a given revision (MG-1725)

**Input**: Design documents from `specs/1725-mg-1725-audio-render-and-preview-operator-create/`

**Tests**: requested by the ledger acceptance; each story writes its test first.

## Phase 1: Setup

(none)

## Phase 2: Foundational

(none: version choice, target checks and manifest exist in src/cli/studio/studio_album_export.cpp)

## Phase 3: User Story 1 - hear an earlier version (P1)

**Goal**: `studio export --format wav --revision ID` writes that version's sound. **Independent test**:
`backlog.cap_0266.ac01_render_revision_audio_headless`.

- [X] T001 [US1] Add case `render_revision` to tests/cli/studio/album_export/studio_album_export_check.cpp: a project with two versions of different notes; export wav of the first by id, without an id, and compare the bytes with direct renders of both scores; check `render`, `revision.id`, size and SHA-256 in result and manifest
- [X] T002 [US1] Register `backlog.cap_0266.ac01_render_revision_audio_headless` beside the other cases of studio_album_export_check in its CMake list under tests/
- [X] T003 [US1] Add format `wav` to `exportFormats`, `cmdExport` and the usage text in src/cli/studio/studio_album_export.cpp: render the addressed score in memory, write `song.wav` through `writeOutput`, put the `render` object into result and manifest

## Phase 4: User Story 2 - clear refusals (P2)

- [X] T004 [US2] Extend case `render_revision`: unknown and malformed id, existing `song.wav` without and with `--overwrite`, dry run, `--exclude-muted`, a song beyond the time limit; each writes nothing or only what it should
- [X] T005 [US2] Refuse `--exclude-muted` for `wav`, and map a renderer refusal to `studio.export.wav`, in src/cli/studio/studio_album_export.cpp

## Phase 5: Polish

- [X] T006 Extend `exportCatalog` (format enum, description, `render`, example) in src/cli/studio/studio_album_export.cpp; regenerate the command references with cmake/goldens_update.cmake class catalogs and the interface index; add a paragraph to docs/cli/README.md
- [X] T007 Build, run the studio and cli suites of the export, and record the fail check (the version choice replaced by the head) in quickstart.md

## Dependencies

T001, T002 before T003; T004 before T005; T006 and T007 last. MVP: user story 1.
