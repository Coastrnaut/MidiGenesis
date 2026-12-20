# Tasks: Guard the evolve search against degenerate bass (MG-2122)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/bass-guard.md, quickstart.md
**Tests**: requested by the acceptance criterion (`backlog.cap_0505.ac01_guard_evolve_search_against_degenera`).

## Phase 1: Setup

- [X] T001 Register the check program `bass_guard_check` (links mg_mcp) and the CTest `backlog.cap_0505.ac01_guard_evolve_search_against_degenera` (pass text `bass_guard_check: OK`, TIMEOUT 600) in tests/core/CMakeLists.txt
- [X] T002 Add the dropped-list row for the new backlog test, sorted, in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: Foundational

- [X] T003 Declare `kBassGuardsVersion` ("mg.bass_guards.v1"), `defaultBassGuardBands()`, `BassMeasures`, `bassRegionLine()`, `measureBassRegion()` and `checkBassRegionGuards()` in include/midigenesis/evolution/melody_guards.h (melody table untouched)

## Phase 3: User Story 1 - a collapse is flagged (P1)

**Independent test**: planted one-pitch and thinned bass regions raise `evolve.guard_alarm.bass_collapse`.

- [X] T004 [US1] Implement the band table (`bass_collapse` alarm; `bass_note_floor` reject floor 0.5, code `evolve.guard.bass_note_ratio`; each with a source), the lowest-note-per-onset line and `checkBassRegionGuards` ("ratio < 0.5" reject then alarm; one pitch over >= 4 notes with >= 2 distinct before: alarm; non-Bass tracks and empty-before regions: nothing) in src/evolution/melody_guards.cpp
- [X] T005 [US1] Core cases in tests/core_standalone/bass_guard_check.cpp: one-pitch collapse (alarm only, passed), thinned 4 of 16 (reject + alarm), healthy regeneration (no finding), pedal bass, empty before, short fill, lead track ignored, table version and sources

## Phase 4: User Story 2 - the winner keeps half (P1)

**Independent test**: the guarded evolve search stores only versions keeping at least half the bass notes in each bass gene region.

- [X] T006 [US2] In src/mcp/tools/evolution_tools.cpp evolve.search guard step, merge `checkBassRegionGuards(copy, base, regions)` into the region report when guards are on; add the bass guard to the guards-on note
- [X] T007 [US2] Search case in tests/core_standalone/bass_guard_check.cpp: a two-track fixture with a bass gene offering a thinning strategy and a healthy one; every stored candidate keeps >= half the bass notes in the region (independent recount), at least one version is rejected `evolve.guard.bass_note_ratio` or flagged `evolve.guard_alarm.bass_collapse`
- [X] T008 [US2] Planted skipped-step report in tests/core_standalone/bass_guard_check.cpp: the same search with guards off yields a winner the independent checker refuses (no alarm, ratio < 0.5), proving the test detects a skipped step

## Phase 5: Polish

- [ ] T009 Build `bass_guard_check` and `melody_guards_check`; run `^(backlog\.cap_0505\.|core\.melody_guards$)` (guards-off digests and five-band table unchanged)
- [ ] T010 Interface index check (no new schema literal, CLI command or MCP tool expected) and the test-honesty entry for the new driver program in tests/r6/end_user_paths/honesty-reasons.json if required

## Dependencies

T001-T003 before US1; US1 (T004) before US2 (T006). T005 and T007/T008 share one file: sequential.

## Implementation strategy

MVP = US1 (core guard); US2 adds the search integration and the planted report.
