# Tasks: Dead-section findings that ignore a lead gap under playing accompaniment

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/song-dead-sections.md](contracts/song-dead-sections.md)

**Tests**: requested by the acceptance (`backlog.cap_0234.ac02_lead_gap_not_dead_section`).

## Phase 1: Setup

- [X] T001 Register `backlog.cap_0234.ac02_lead_gap_not_dead_section` (`mg_core_tests song_measure_check dead`, PASS_REGULAR_EXPRESSION "song_measure_check dead: OK") in `tests/analysis/CMakeLists.txt`

## Phase 2: User Story 1 - Find the bars where nothing sounds (P1)

**Independent test**: a lead rest over playing bass and drums gives no finding; a later two-bar full stop gives one
finding of 2 bars.

- [X] T002 [US1] Add the `dead` case to `tests/analysis/song_measure_check.cpp`: the planted song; a held note across the bar line keeps the bar alive; a muted part does not; velocity-0 notes do not; leading empty bars are reported; a note ending on a bar line adds no bar; an empty song gives no finding and 0 bars examined
- [X] T003 [US1] Add `deadSections()` and `deadSectionsJson()` in `include/midigenesis/analysis/dead_sections.h` and `src/analysis/dead_sections.cpp` (code `song.dead_section`, advisory, violated, `locateNotes(c, -1, {}, start, end)`, extra first_bar and bars; result = `findingsJson` plus `bars_examined`, `outcome`, `note`)
- [X] T004 [US1] Add `studio song dead-sections` to `src/cli/studio/studio_song_measure.cpp` (param `branch` only; read-only; examples exit 0 and one unknown parameter exit 2)

## Phase 3: Polish

- [X] T005 Regenerate the generated references (`cmake/regen_generated.cmake`)
- [X] T006 Build Release and run the feature test and the studio catalogue suites

## Dependencies

T003 before T004.

- Deferred (not a task of this branch): the `tests/test-audit.tsv` row comes from the lead's census regeneration (`mg_repo_check test-audit --write` on the release census); owner rule 2026-12-19, minimal builds and own tests, leaves it to the gate.

## Converge 2026-12-19

Assessed the code against spec, plan and tasks after the targeted build: no unbuilt work; nothing appended.
