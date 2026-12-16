# Tasks: Undeclared cross-track links in the album check

**Input**: Design documents from `specs/1417-mg-1417-album-musician-guard/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/album-links.md, quickstart.md

**Tests**: requested by the spec (AC-1 names a test). By the owner's 2026-12-12 direction they are written and
compiled, not run; test tasks end at "compiles", and T013 is the run in the owner's final test run.

**Organization**: by user story. US1 = see undeclared links (P1); US2 = read the count without changing the verdict
(P2).

## Format: `[ID] [P?] [Story] Description`

## Amendment tasks (2026-12-12, lead decision 17:58)

- [X] T014 [US1] Replace the figure collection, declared rule and counts in `src/composer/album_metrics.cpp` with a call to `mg::analysis::albumLinks` (bible motifs as `AlbumMotifInput` at the first produced song's ppq, `draws` 1); `undeclared` = its `linkCount`; figures = its first 8 links (steps, songs from places); pairs from the places of every listed link; `pairsComplete` = links listed == link count; `not_applicable` with its reason when it measures nothing
- [X] T015 [US1] Change `LinkFigure` to MG-1234 steps and add `pairsComplete` and `source` in `include/midigenesis/composer/album_metrics.h` and `albumLinksToJson()`
- [X] T016 [US1] Rework `tests/album/checks/album_undeclared_links_check.cpp` for MG-1234 figures: shared figure (also at another transposition and tempo), declared motif held out, partial overlap undeclared, no shared figure, repeated notes now a figure, one produced song, planted declared-only failure, more than 8 figures, refusals, deterministic bytes, MG-695 results unchanged; compiles
- [X] T017 Build both macOS trees with warnings as errors; read the whole diff of the feature

## Phase 1: Setup

- [X] T001 Confirm the lane files exist and nothing else is touched: `include/midigenesis/composer/album_metrics.h`, `src/composer/album_metrics.cpp`, `tests/album/checks/`, `tests/composer.cmake`

## Phase 2: Foundational

- [X] T002 Declare `LinkFigure` (`intervals`: 5 integers; `tracks`: album track ids, album order, each once) and `AlbumLinks` (`status` `measured` | `not_applicable`; `reason`; `figureNotes` = 6; `declared`; `undeclared`; `pairs` "unordered pairs sharing at least one undeclared figure; earlier song first; album order"; `figures` "up to 8 ... most songs first, then intervals ascending"; `notMeasured`; `note`) plus `albumLinks()` and `albumLinksToJson()` in `include/midigenesis/composer/album_metrics.h`, with the contract comment

## Phase 3: User Story 1 - See links the bible does not declare (P1) MVP

**Goal**: an album whose songs share an undeclared six-note figure reports at least one undeclared link and the pair.

**Independent Test**: `core.album_links_undeclared` scenarios 1-4 and 6 of quickstart.md (written, not run).

- [X] T003 [US1] Implement figure collection in `src/composer/album_metrics.cpp`: for each produced song, every six consecutive notes of each `searchLines()` line give a five-interval key; skip keys whose intervals are all 0 (FR-002); a set of song indexes per key (a figure repeated in one song counts once)
- [X] T004 [US1] Implement the declared rule in `src/composer/album_metrics.cpp`: forms of every searchable declared motif (`formsOf`); a key is declared when a form's intervals contain it contiguously or it contains a whole form (FR-003)
- [X] T005 [US1] Implement counts in `src/composer/album_metrics.cpp`: `declared` = searchable declared motifs with hits (`findMotif`) in 2 or more songs; `undeclared` = undeclared keys in 2 or more songs; `pairs` from those keys (each unordered pair once, earlier song first, album order); `figures` first 8 by songs descending then intervals ascending (FR-004, FR-005)
- [X] T006 [US1] Implement status, refusals and `notMeasured` in `src/composer/album_metrics.cpp`: `ws.album.metrics` when `scores.size() != a.tracks.size()`, `ws.album.bible` when a motif does not resolve, `not_applicable` with a reason when fewer than 2 songs have a version (FR-006, FR-010)
- [X] T007 [US1] Implement `albumLinksToJson()` in `src/composer/album_metrics.cpp` with the contract keys (`status`, `reason`, `figure_notes`, `declared`, `undeclared`, `pairs`, `figures`, `not_measured`, `note`; serialized sorted by the project `Json`)
- [X] T008 [P] [US1] Write `tests/album/checks/album_undeclared_links_check.cpp`: constructed albums for quickstart scenarios 1-6 (shared figure at two transpositions, the same figure declared, no shared figure, six repeated notes, one produced song, the planted declared-only measurement that must read 0 and be rejected); an album with more than 8 shared undeclared figures whose `undeclared` count exceeds the 8 listed (SC-005); two calls on the same album give identical JSON bytes (FR-009); prints `album_undeclared_links_check: OK`
- [X] T009 [US1] Register `album_undeclared_links_check` (mg_core_tests, linked to mg_core, `mg_apply_flags`) and CTest `core.album_links_undeclared` (PASS_REGULAR_EXPRESSION `album_undeclared_links_check: OK`, TIMEOUT 300) in `tests/composer.cmake`; build the core and full trees: compiles (written, not run)

## Phase 4: User Story 2 - Count beside the verdict, verdict unchanged (P2)

**Goal**: the existing MG-695 results and autonomous album items are untouched.

**Independent Test**: scenario 7 of quickstart.md (written, not run).

- [X] T010 [US2] Add to `tests/album/checks/album_undeclared_links_check.cpp` the comparison of `albumChecksToJson(checkAlbumConstraints(...))` bytes before and after `albumLinks()` on every constructed album (SC-004), and confirm by reading the diff that `checkAlbumConstraints`, `measureAlbum`, `albumCheckReport` and `checkItems` are not changed (FR-007): compiles

## Phase 5: Requests and polish

- [X] T011 Post under "Needs from other lanes" in `docs/lab/macos.md`: the CLI lane wires `links` into `cmdAlbumCheck` (`src/cli/studio/studio_album_export.cpp`), adds `links` as an optional object to its output schema, and adds `cli.studio.album_check_undeclared_links` (tests/cli); the lead adds the test-audit and dispositions rows for `core.album_links_undeclared`
- [X] T012 Build both macOS trees with warnings as errors (`macos-appleclang`, `macos-appleclang-core`): no errors
- [ ] T013 Deferred to the owner's final test run: run `core.album_links_undeclared` (and, once the CLI lane lands, `cli.studio.album_check_undeclared_links`); until then the status is "written, not run"

## Status (2026-12-12)

- T001-T012 done in def96c9cb; T014-T017 (amendment, MG-1234 as the one measure) replace that code; both macOS trees build with warnings as errors.
- T011 posted in docs/lab/macos.md ("Needs from other lanes").
- T013 open on purpose: the run waits for the owner's final test run; status "written, not run".

## Dependencies

- T002 before T003-T007; T003-T006 before T007; T008 can be written beside T003-T007; T009 after T008; T010 after T008.
- US2 depends on US1's function existing; it changes no product code.

## Parallel opportunities

- T008 (test file) beside T003-T007 (product file).

## Implementation strategy

MVP is US1 (T001-T009); US2 adds one comparison to the same test. Requests (T011) go out with the first report.

## Phase 6: Convergence

- [X] T018 Update quickstart scenario 4 in `specs/1417-mg-1417-album-musician-guard/quickstart.md` to the amended rule (six repeated notes in two songs are one link, as in MG-1234) and add the tempo, partial-overlap and more-than-8 scenarios the test covers, per Edge Cases (amendment 2026-12-12) (contradicts)
- [X] T019 Re-evaluate CHK010 in `specs/1417-mg-1417-album-musician-guard/checklists/album-links.md` against the amended assumption (figure definition from MG-1234, not the MG-743 interval representation) and reword or untick it, per Assumptions (partial)

## Phase 7: Wiring (lead 2026-12-12 19:43 EST: done means reachable)

- [X] T020 `studio album check` reports `links` (album::albumLinksToJson) beside `order` and `palette` in `src/cli/studio/studio_album_export.cpp`; a bible motif that does not resolve gives `links.status` not_applicable with its reason, and the outcome never depends on the links
- [X] T021 Write the CLI test `cli.studio.album_check_undeclared_links` (mode `links` of `tests/cli/studio/album_export/studio_album_export_check.cpp`, registered in `tests/core/CMakeLists.txt`): the same song on two tracks gives undeclared links naming the pair, equal to the core measurement; written and compiled, not run
- [ ] T022 Lead (Windows): regenerate the command catalog goldens (`cmake/goldens_update.cmake`) once the `album check` output schema names `links`; the schema text is left unchanged here so no golden moves
