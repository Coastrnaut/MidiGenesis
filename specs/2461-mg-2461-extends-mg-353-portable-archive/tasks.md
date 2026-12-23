# Tasks: MG-2461 Extends MG-353 Portable archive

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/archive-description.md, quickstart.md
**Tests**: required (acceptance criteria name backlog.r8_188.ac01..ac03). No provider calls; no metric registry rows.

Feature regex: `^backlog\.r8_188\.ac0[1-3]$|^core\.archive_description_standalone$`
Regression regex: `test_workspace_archive|^core\.workspace_archive_standalone$|archive_check|r6_archive|^cli\.ws`

## Phase 1: Setup

- [ ] T001 Add `kArchiveDescriptionEntry = "description/archive.json"`, `kArchiveReadmeEntry = "description/README.txt"` and `kArchiveDescriptionSchema = "mg.archive.description/1"` to include/midigenesis/workspace/archive.h, and document both entries in the header's layout comment

## Phase 2: Foundational

- [ ] T002 Add `virtual Result<std::vector<TableCatalogue>> schemaCatalogue()` with a default ws.store.not_supported to the WorkspaceStore interface in include/midigenesis/workspace/store.h; implement it in src/workspace_qt/sqlite_store.cpp from the SQLite table and column lists (names only, ordered by name)
- [ ] T003 Create include/midigenesis/workspace/archive_description.h and src/workspace/archive_description.cpp (Qt-free; picked up by the mg_core module glob, src/CMakeLists.txt:12-22): `buildArchiveDescription(entries, writtenBy, schemaVersion, catalogue)` -> Json and `archiveReadmeText(description)` -> UTF-8 text. Rules from data-model.md quoted: "every archive entry name matches exactly one pattern; every entry's format id is in `formats`"; roles "manifest | snapshot_manifest | database | asset | render_midi | render_notes | render_index | description | readme"; format ids "smf1, json, sqlite3, utf8_text, container_stored, deflate (only when the archive was written with --compact)"; a table or column not on the fixed meanings list gets "no description yet"; at most 64 KiB; no paths, keys, prompts or transcripts (FR-010)

## Phase 3: User Story 1 - Someone without MidiGenesis can understand an archive (P1)

**Goal**: every new archive carries the description and reading guide. **Independent test**: backlog.r8_188.ac01/ac02.

- [ ] T004 [US1] In exportArchive (src/workspace/archive.cpp) build the description from the staged snapshot (catalogue via the opened staging store, writtenBy, BackupManifest schema version) and write both entries before the manifest, listed in mgarchive.json entries with SHA-256 and size; snapshot, snapshot manifest and renders bytes unchanged (FR-001..FR-005, FR-007)
- [ ] T005 [US1] Accept `kArchiveDescriptionEntry` and `kArchiveReadmeEntry` in inspectArchive's entry allow list (src/workspace/archive.cpp ~252-256); expose `bool descriptionPresent` on ArchiveInspection in include/midigenesis/workspace/archive.h
- [ ] T006 [P] [US1] Write tests/core_standalone/archive_description_check.cpp (mg_core only): every role pattern matched once, unknown table marked "no description yet", overlapping patterns refused, size bound, no path-like text; register `core.archive_description_standalone` in tests/workspace_saving.cmake (PASS_REGULAR_EXPRESSION "archive_description_check: OK")
- [ ] T007 [US1] Write tests/workspace_qt/test_archive_description.cpp slots `roles_and_formats` (ac01: real SQLite export; every entry has one role and format on the list; writer, versions and every snapshot table present; README.txt names every folder and says how to get the notes; planted `no-description`: an archive written without the two entries fails) and `self_contained` (ac02: read renders with the container reader and an independent JSON parse, compare each head's .notes.json with its .mid notes; planted `unlisted-format` and `notes-mismatch` fail); register with mg_add_qtest and `add_test(NAME backlog.r8_188.ac01 ...)`, `backlog.r8_188.ac02` in tests/workspace_saving.cmake (RUN_SERIAL)

## Phase 4: User Story 2 - Opening an archive tells me which renders are missing (P1)

**Goal**: render section in the open report. **Independent test**: backlog.r8_188.ac03.

- [ ] T008 [US2] Add `RenderPresence` and `archiveRenderPresence(const ArchiveInspection&, StoreReader&)` to include/midigenesis/workspace/archive_renders.h / src/workspace/archive_renders.cpp: one state per branch head "present | missing | empty_song | over_limit" (FR-006)
- [ ] T009 [US2] Carry the render presence and description flag in ArchiveOpenReport (include/midigenesis/workspace/archive_open_report.h, src/workspace/archive_open_report.cpp): `archiveOpenReportLines` keeps today's three lines first, then the render line and the description line; `archiveOpenReportJson` gains `renders` and `description`; print them in `midigenesis_ws restore` (src/cli_ws/ws_cli.cpp ~776); a failure stays read-only and never changes the exit code
- [ ] T010 [US2] Add slot `open_report_renders` to tests/workspace_qt/test_archive_description.cpp (ac03): renders off -> every head missing; more heads than kMaxRenderedHeads -> only the extra heads "over limit"; all present -> "all present"; a branch whose head has no notes -> "empty song"; a pre-feature archive (made in the test by writing the same song without the two description entries, as MG-353 passed) -> "description: none" and import unchanged; planted `no-render-section` fails; register `backlog.r8_188.ac03`

## Phase 5: User Story 3 - Hardened import stays in force (P3)

- [ ] T011 [US3] In the same ac03 slot, alter one byte of `description/archive.json` after export and expect the MG-354 checksum refusal; run the regression regex unchanged (FR-008)

## Phase 6: Polish

- [ ] T012 Regenerate the interface index for the new schema literal `mg.archive.description/1` and add the new test programs to any governance lists the build requires (honesty reasons / core-step-dropped-tests rows), per the common brief
- [ ] T013 Run the feature and regression regexes through the test pool (quickstart.md); record results per feature

## Dependencies

T001 -> T002, T003 -> T004, T005 -> T006, T007; T008 -> T009 -> T010 -> T011; T012, T013 last. US2 needs T005 (descriptionPresent).

## Parallel

T006 with T007 (different files); T008 with T004/T005 after T003.

## Strategy

MVP: US1 (description). Split if over 3 h: part 1 = T001-T007, part 2 = T008-T011. Studio display of the render
section (src/gui) is a split for the studio window slot (FR-011).
