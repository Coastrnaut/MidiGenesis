# Tasks: Located album findings and order ties (MG-1419)

**Input**: plan.md, spec.md, data-model.md, contracts/studio-album-findings.md, research.md
**Tests**: requested by the spec (AC-2, AC-3, FR-013).

## Phase 1: Setup

- [X] T001 Create the shared G146 test driver skeleton tests/cli/studio/album_g146/album_g146_check.cpp (memory workspace host, studio::run, MGL song writer, mode dispatch, "album_g146_check: OK <mode>")

## Phase 2: Foundational

- [X] T002 Add `rank` and `ties` to `ArcBaseline` in include/midigenesis/composer/album_metrics.h and compute them from the distribution in src/composer/album_metrics.cpp (rank = 1 + orders with a strictly lower score; ties = orders with an equal score, minus 1 for the album order when exhaustive)

## Phase 3: User Story 1 - Located album findings (P1)

**Goal**: every finding names track, seam and subject; a reprise is never a duplicate.
**Independent test**: `cli.studio.album_finding_located`.

- [X] T003 [US1] Declare the builder in include/midigenesis/composer/album_findings.h (schema "mg.album.findings/1"; AlbumFinding kind palette | reprise | near_duplicate; seam {from, to, join} or null with "no seam (one track)")
- [X] T004 [US1] Implement albumFindings and albumFindingsJson in src/composer/album_findings.cpp from checkAlbumConstraints, analysis::albumMotifMap and analysis::albumDuplicates; order by position, kind, bar, part; counts and not_measured
- [X] T005 [US1] Add the command `studio album findings` in src/cli/studio/studio_album_findings.cpp (read-only, catalog params album, output schema, outcome listed) and register it in src/cli/studio/studio_commands.cpp
- [X] T006 [US1] Add mode `findings` to tests/cli/studio/album_g146/album_g146_check.cpp: three songs (motif in 1 and restated transposed in 3, an off-palette part in 2), checks of FR-002..FR-006a, read-only and byte-identical repeat; planted faults (a) count-only finding, (b) reprise relabelled near_duplicate rejected by the validator; the undeclared copy gives a near_duplicate finding
- [X] T007 [US1] Register `cli.studio.album_finding_located` in tests/core/CMakeLists.txt (PASS "album_g146_check: OK findings")

## Phase 4: User Story 2 - Ranked orders and exact ties (P2)

**Goal**: rank and ties depend on scores only.
**Independent test**: `cli.studio.album_arc_identical_tie`.

- [X] T008 [US2] Add the option --rank to src/cli/studio/studio_album_arc.cpp writing rank, ties and tie_statement (output schema too); without it the output is unchanged
- [X] T009 [US2] Add mode `tie` to tests/cli/studio/album_g146/album_g146_check.cpp: an album with two identical tracks, each of classic-v1, rise-v1, arch-v1 with --rank (and without it: no rank fields): rank, percentile, ties, score equal after swapping them (album order re-stored), tie stated, every order compared, the pre-existing arc fields equal a direct arcBaseline call (FR-008); planted (c) a rank by enumeration position differs and is rejected
- [X] T010 [US2] Register `cli.studio.album_arc_identical_tie` in tests/core/CMakeLists.txt (PASS "album_g146_check: OK tie")

## Phase 5: Polish

- [X] T011 Regenerate command-catalog.md, cli-reference.md and the studio.py api block with cmake/regen_generated.cmake
- [X] T012 Regenerate the interface index (tests/resources/generated/reference/interfaces/interface-index.json) and check 0 defects
- [X] T013 Add core-step dropped rows if the gate's core filter drops the new tests (tests/governance/gate_core_step/core-step-dropped-tests.tsv); build and run the targeted tests

## Dependencies

T001 -> T006, T009; T002 -> T008, T009; T003 -> T004 -> T005 -> T006 -> T007; T011..T013 last.
Parallel: T002 and T003 (different files).

## Implementation strategy

MVP is US1 (AC-2); US2 adds the AC-3 fields.
