# Tasks: Album, export, analyze and metrics commands on workspace revisions

**Input**: Design documents from `specs/691-mg-691-album-export-analyze-and-metrics-commands-on-wor/`
**Tests**: requested (named tests, test-first): `core.r6_studio_album`, `core.r6_studio_export_manifest`,
`cli.r6_studio_analyze`.

## Phase 1: Setup

- [X] T001 Create the test folder tests/cli/studio/album_export/ with a README line naming the three tests and the R6-004 fixture songs used (tests/fixtures/r6/main/songs/main-01..03.mgl)

## Phase 2: Foundational

- [X] T002 Add trailing `ws::StoreOpener storeOpener;` to `studio::Host`, trailing `ws::WorkspaceStore* store = nullptr;` and `const Host* host = nullptr;` to `studio::Invocation` (set in `run()`; analyze finding U1) and declare `void addAlbumExportCommands(Registry& r);` in src/cli/studio_core.h
- [X] T003 Forward the MG-691 options in one block of `run()` in src/cli/studio_core.cpp: flags `all`, `apply`; values `seeds`, `mgl`, `file`, `title`, `keys`, `id`, `slot`, `reason`, `album-base` -> `album_base`, `album-revision` -> `album_revision`; `--mgl FILE` opens the song like `--spec` when neither `--project` nor `--input` is given, and `--mgl` with `--project`/`--input` is `studio.usage.song`
- [X] T004 Set `h.storeOpener = ws::sqliteStoreOpener();` in src/cli_ws/studio_host.cpp and call `addAlbumExportCommands(r)` from `addBuiltinCommands` in src/cli/studio_commands.cpp
- [X] T005 Create src/cli/studio_album_export.cpp with the revision addressing helper (`--revision` via `snapshotAt`, else head of `--branch`, both together `studio.usage.snapshot`), the export-manifest writer (`mg.studio.export_manifest/1`, sorted keys, no time, no path, files sorted by name) and the `--seeds` parser ("comma-separated whole numbers 1..18446744073709551615 without spaces, unique, 1 to 100 of them", else `studio.usage.seeds`)

## Phase 3: User Story 1 - Export an exact revision (P1)

**Independent test**: `core.r6_studio_export_manifest`.

- [X] T006 [US1] Write tests/cli/studio/album_export/studio_album_export_check.cpp mode `export`: two-revision memory workspace (test host keeping one MemoryWorkspaceStore), export mid/musicxml/mgproj/package of the FIRST revision, compare every file byte for byte with `midi::writeSmf(midi::compositionToSmf(c))`, `exporter::toMusicXml(c).xml`, `projectText(c)` and `exporter::exportBundle(c, nullptr, dir, "song", {})` of `snapshotAt(first).envelope.score`; manifest fields and hashes; second export byte-identical with `--overwrite`; refusals: existing file (7), output inside project (7), unknown format (2), unknown revision (2), archive without store opener (7); dry run writes nothing
- [X] T007 [US1] Register `core.r6_studio_export_manifest` in tests/core/CMakeLists.txt (mg_core_tests runner, links mg_studio_cli mg_core)
- [X] T008 [US1] Implement `studio export` (formats mid, musicxml, mgproj, package, archive) with catalog record in src/cli/studio_album_export.cpp; archive via `ws::exportArchive(store, request{target, now from --clock}, host store opener)`; needs the opened store, so the handler receives it through the Invocation

## Phase 4: User Story 2 - Analyze a named revision (P1)

**Independent test**: `cli.r6_studio_analyze`.

- [X] T009 [US2] Write tests/cli/studio/album_export/r6_studio_analyze.cmake: temporary project via `midigenesis_ws create` and import of main-01.mgl; `studio analyze --all` (count == registry_size, ids unique, null when unknown, `diagnostic, not quality`), `analyze` (scope baseline, 39 entries), `metrics`, `--seeds 1,2` on the project and on `--mgl`, parity of `analyze --all` between midigenesis_ws and midigenesis_studio_core on the same file; all five exports incl. archive on the project; album create/add-track/check/export; write the transcript
- [X] T010 [US2] Register `cli.r6_studio_analyze` in tests/cli/CMakeLists.txt
- [X] T011 [US2] Implement `studio analyze` and `studio metrics` (registry report only; baseline = ids of `analysis::computeMetrics`; seeds through `analysis::seedVariance` with the listed seeds; `studio.validation.no_plan` (5) without an attached plan) with catalog records in src/cli/studio_album_export.cpp

## Phase 5: User Story 3 - Album headless (P2)

**Independent test**: `core.r6_studio_album`.

- [X] T012 [US3] Write mode `album` of tests/cli/studio/album_export/studio_album_export_check.cpp: create (title+keys and file), second create refused (7), add-track of three R6-004 songs, stale `--album-base` refused (7), order preview vs `--apply`, check with a palette that covers the songs (palette pass) and one that misses a program (palette fail listing it), order rules present, outcome; export byte-identical with `album::exportBundle` of the same album revision; `--album-revision` of revision 1; refusal on a host without persistent store (7)
- [X] T013 [US3] Register `core.r6_studio_album` in tests/core/CMakeLists.txt
- [X] T014 [US3] Implement `studio album create|add-track|order|check|export` with catalog records in src/cli/studio_album_export.cpp (needsPersistentStore; writes for create, add-track, order with apply)

## Phase 6: Polish

- [X] T015 [P] Write docs/lab/engineering/rounds/round6/contracts/album-export-analyze.md and update the command groups line in docs/cli/README.md
- [X] T016 Regenerate docs/lab/reference/cli/command-catalog.md (`mg_core_tests r6_studio_catalog_check docs ... --write`) and run the catalog tests
- [X] T017 Run the named tests and the full Release ctest; copy the transcript to .autonomy/evidence/MG-691/

## Dependencies

T001-T005 before all stories; US1, US2, US3 share src/cli/studio_album_export.cpp, so their implementation tasks run in
order T008 -> T011 -> T014; test files of different stories can be written in parallel. Polish after all stories.

## Implementation Strategy

MVP = US1 (export + manifest), then US2 (analyze/metrics), then US3 (album).
