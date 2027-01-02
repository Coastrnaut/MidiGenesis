# Tasks: A reference melody given to the originality check can state its time grid (MG-4009)

**Input**: specs/4009-mg-4009-originality-reference-ppq/ (spec, plan, research, data-model, contracts, quickstart)
**Tests**: required, written first and seen red.

## Phase 1: Setup

- [x] T001 Add tests/core_standalone/mg4009_screen_ppq_check.cpp (mg_mcp, built like r6_mcp_screen_check) with the cases `read`, `combined`, `named`, `refused` and `album`, registered in tests/originality_screen.cmake as `mcp.screen_reference_ppq`, `core.screen_ppq_combined`, `mcp.screen_reference_ppq_named`, `mcp.screen_reference_ppq_refused` and `core.album_screen_ppq`

## Phase 2: Foundational

- [x] T002 Add the optional `ppq` ("whole number, 1 to 32767") and `notesGiven` to `ScreenSource` in include/midigenesis/analysis/originality_screen.h, and in src/analysis/originality_screen.cpp the functions that give the grid and its source (data-model.md), used at :168, :588 and in `referenceSong` :70, and in `referenceSong` of src/analysis/detector_comparison.cpp:28 (FR-002)

## Phase 3: User Story 1 - The melody counts in its own grid (P1)

**Independent test**: `mcp.screen_reference_ppq`, `core.screen_ppq_combined`, `core.album_screen_ppq`

- [x] T003 [US1] Write the case `read`: a long reference melody that shares one passage with the song, long enough for the exact run and short enough to stay under the overlap threshold, sent through `score.screen` in 480, 960 and 96 ticks with its grid; outcome, overlap, run and bars equal in all three; one call with three references in different grids; see it red (decision 494: no red run in the logs)
- [x] T014 [US1] Write the case `combined` in tests/core_standalone/mg4009_screen_ppq_check.cpp: with all tracks together 8 quarter notes in 96 ticks are a hit with their grid, and 8 eighth notes in 960 ticks are none; see it red (decision 494: no red run in the logs) (SC-001)
- [x] T004 [US1] Write the case `album`: two songs in 960 ticks with such a passage give the same `a_vs_b` and `b_vs_a` as in 480, and `hit_tracks` names the track that hit only by the exact run; see it red (decision 494: no red run in the logs)
- [x] T005 [US1] Add the field and the text of contracts/reference-ppq.md to the tool in src/mcp/tools/inspection_tools.cpp and pass it on (FR-001, FR-006)
- [x] T006 [US1] Pass the song's grid in `screenSide` in src/analysis/album/album_duplicates.cpp:108-122 and read `run_hit` for `hit_tracks` (FR-007)

## Phase 4: User Story 2 - An assumed grid is named (P1)

**Independent test**: `mcp.screen_reference_ppq_named`

- [x] T007 [US2] Write the case `named` (FR-003, FR-004, FR-008): without the field the report equals the one without this feature plus `ppq` 480 and `ppq_source` assumed; in the core, a stated grid gives "stated", a source with a song "song", and a source with a song built from given notes "stated" or "assumed"; see it red (decision 494: no red run in the logs)
- [x] T008 [US2] Write the two keys on every source in src/analysis/originality_screen.cpp (FR-003, FR-004)

## Phase 5: User Story 3 - A wrong grid is refused (P2)

**Independent test**: `mcp.screen_reference_ppq_refused`

- [x] T009 [US3] Write the case `refused` (FR-005): 0, -480 and 32768 through the tool, and in the core a source with a song in 480 and a stated 960; each refusal names the label; an equal grid passes; see it red (decision 494: no red run in the logs)
- [x] T010 [US3] Add the check beside the label checks in src/analysis/originality_screen.cpp, before any time map is built (FR-005); the input form of the tool keeps wide limits, so that the refusal with the label is the one that the caller sees

## Phase 6: Polish

- [x] T011 Renew tests/fixtures/mcp/interop/tools.catalog.txt and the generated tool and interface lists with their tools; update `score.screen` in docs/mcp/README.md
- [x] T012 (decision 494: planted runs not made, no log, no results in plan.md) Planted faults, one build each, noted in plan.md "Results": the tool passes 480 on instead of a valid grid (`read` red), the whole-song reading keeps 480 (`combined` red), `ppq_source` left out (`named` red), a song built from given notes called "song" (`named` red), the check left out (`refused` red), a differing grid beside a song accepted (`refused` red), the album route without the grid (`album` red), `hit_tracks` reads only the overlap (`album` red)
- [x] T013 Run `screen|originality|album|r6_mcp|mcp_interop|reference_guard|toolsafety|tools_catalog`

## Dependencies

T001 and T002 first; T014 belongs to User Story 1 (its number is the next free one); User Story 1, 2 and 3 in this order; then T011 to T013. T006 can be done beside T005.
