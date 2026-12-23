---
description: "Tasks for MG-2664 album, export, analyze and metrics contracts"
---

# Tasks: Album, export, analyze and metrics contracts (MG-2664)

**Input**: `specs/2664-mg-2664-extends-mg-691-album-export-analyze-and-metrics-commands-on/`

**Tests**: the feature is a test (cli.album_export_contracts).

## Phase 1: Setup

- [X] T001 Create tests/cli/studio/album_export/album_export_contracts.cmake with `cmake_minimum_required(VERSION 3.25)` first, the fail/run/expect helpers and a project from frozen songs (import main-05, album create, add-track main-01 t1, main-02 t2, main-05 t3)

## Phase 2: Foundational

- [X] T002 Add the comparison macros (`ids_equal(listA listB what)`, `int_equal(a b what)`, `state_equal(a b what)`) that set a result variable, so each planted fault runs the same macro in tests/cli/studio/album_export/album_export_contracts.cmake

## Phase 3: User Story 1 - exact metric ids (P1)

- [X] T003 [US1] Read the catalogue ids (rows `| N | \`id\` |`) from tests/resources/generated/reference/metrics/metric-catalog.md and the ids of `studio analyze --all --json` (`result.report.metrics[].id`); require equal lists in order, each once; planted: one id dropped must be rejected, in album_export_contracts.cmake

## Phase 4: User Story 2 - audio confinement (P1)

- [X] T004 [US2] For mp3, flac, ogg, aiff: `studio export --format F --out DIR` exits 2 with `studio.usage.params` (message naming `params/format`) and DIR holds no file; `--format wav`: `render` in result and manifest, `song.wav` exists; `--format package`: `preview.wav` present and no SoundFont record file beside it, in album_export_contracts.cmake

## Phase 5: User Story 3 - key flow and energy (P2)

- [X] T005 [US3] Compute the expected key flow from the songs' KEY lines (relative-major circle-of-fifths distance) for t1,t2,t3 (4) and, for a second album of the same songs added in the order t2,t1,t3, for that order (2); compare with `result.order.key_flow` of `studio album check`; positions 1..3, energies 0..1, the same energy per track in both orders; planted: key_flow + 1 rejected, in album_export_contracts.cmake

## Phase 6: User Story 4 - read-only export (P2)

- [X] T006 [US4] Record `midigenesis_ws info <project> --json` and the album token; run `studio export` for mid, musicxml, mgproj, archive, package, production, wav and `studio album export`; compare after each; planted: a changed token rejected, in album_export_contracts.cmake

## Phase 7: Polish

- [X] T007 Register cli.album_export_contracts in tests/cli/CMakeLists.txt beside cli.r6_studio_analyze (PASS_REGULAR_EXPRESSION "album_export_contracts: OK", TIMEOUT 900); run mg_repo_check cmake-script-policy
- [X] T008 Build midigenesis_ws; run `ctest -R "^cli\.(album_export_contracts|r6_studio_analyze)$"` and record AC-1 by name

## Dependencies

T001 -> T002 -> T003..T006 (same file, in order) -> T007 -> T008.

## Implementation strategy

US1 first (exact ids), then the others in the same script; all in one file, so no parallel tasks.
