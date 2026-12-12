# Tasks: Album cross-track motif link rate with a chance baseline

**Input**: Design documents from `specs/1234-mg-1234-album-cross-track-motif-link-rate-with-a-chance-baseline/`

**Tests**: asked for by the acceptance rows. They are written and compiled in this work; every run is deferred to the final test run (build-1000 rules).

## Phase 1: Setup

- [ ] T001 Read the fingerprint, the motif map command and its helpers (src/analysis/diversity.cpp, src/cli/studio/studio_album_motifs.cpp, src/cli/studio/studio_album_common.h)

## Phase 2: Foundational

- [ ] T002 Declare options, report types, measurement and JSON functions in include/midigenesis/analysis/album_links.h per data-model.md

## Phase 3: User Story 1 (Priority: P1)

**Independent test**: CTest `core.album_links` and `cli.studio_album_links`.

- [ ] T003 [US1] Write tests/core_standalone/album_links_check.cpp: planted inner-voice motif above chance with located links; top line only lower (planted failure); unrelated album within chance; no motifs given equals an empty list (planted failure of a bible-only rate); declared motif held out; short motif listed; figures equal the public fingerprint; one song, no songs and songs without version not measured; same seed same report
- [ ] T004 [US1] Register `core.album_links` in tests/core/CMakeLists.txt
- [ ] T005 [US1] Implement the measurement in src/analysis/album/album_links.cpp (FR-002..FR-010)
- [ ] T006 [US1] Add the command and its catalog entry in src/cli/studio/studio_album_links.cpp, declare it in src/cli/studio/studio_core.h and register it in src/cli/studio/studio_commands.cpp (FR-001, FR-008)
- [ ] T007 [US1] Write tests/cli/studio_album_links.cmake and register `cli.studio_album_links` in tests/cli/CMakeLists.txt: measured album, album without motifs, one-song album, no album, unknown revision, Qt-free host refusal, same bytes on repeat

## Phase 4: Polish

- [ ] T008 Compile mg_core, the test program and the command-line programs; record it in evidence/build.txt
- [ ] T009 Run `core.album_links` and `cli.studio_album_links` (run deferred to the final test run)
- [ ] T010 Regenerate the generated command catalogs (handed to the lead; list in evidence/build.txt)

## Dependencies

Phase 2 before 3; Phase 4 last.

## Parallel opportunities

Test files and core files are different files and can be written side by side.

## Implementation strategy

User story 1 alone is a usable first version; the later stories add cases to the same files.
