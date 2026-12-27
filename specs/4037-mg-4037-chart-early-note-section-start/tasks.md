# Tasks: an early note at a section's first beat (MG-4037)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/early-note.md](contracts/early-note.md)
**Tests**: requested by the spec (SC-001..SC-004); CTest `^chart\.early_note`.

## Phase 1: Setup

- [X] T001 Record the before table of every chart fixture's `midi-export` with the binary of main 9a930de72b (both dialects, with and without `--sound-programs`) in tests/fixtures/chart/mg4037/before.tsv
- [X] T002 Reproduce the refusal on a synthetic chart with `late=-20` on a later section's first step and `late=-30` on the first section's, with the binary of main 9a930de72b (research.md)

## Phase 2: Foundational

- [X] T003 Add `early` ("ticks its own negative `late` moved it ahead of its written step: `-late * 120 / 100` when the builder applies late, else 0") and `pattern` to the placed note, set for every note a pattern event places, in src/mgl/chart_expand.cpp
- [X] T004 Give derived copies the parent's `pattern` and `early` ("the parent's, less a positive `later` shift"; a negative `later` keeps it), and make the derive window and mutes test an early note before its section by its written time, in src/mgl/chart_expand.cpp

## Phase 3: User Story 1 - a pushed note in a later section (P1)

**Independent test**: `mg_core_tests chart_early_note_check later`

- [X] T005 [US1] Give a note before its section's first tick whose written time is inside the section bar 1 of that section, in src/mgl/chart_expand.cpp
- [X] T006 [P] [US1] Test `later`: 4 pushed notes move 24 ticks and 2 held notes stay against the late=0 twin, one sounds in section 1, the section table rows equal the twin's, bar 1 used, and the SMF has no overlap and no zero-length note, in tests/core_standalone/chart_early_note_check.cpp

## Phase 4: User Story 2 - the first section (P1)

**Independent test**: `mg_core_tests chart_early_note_check first`

- [X] T007 [US2] Give the remark `chart.note.early_start` ("section \"S\": a note of lane L in bar 1 is pushed before the song's start by late=N; it starts at the song's start"), once per section and lane, when the pushed note lies before tick 0, in src/mgl/chart_expand.cpp and src/mgl/chart_codes.cpp
- [X] T008 [P] [US2] Test `first`: start 0, one remark naming section, lane and late at note level, the section counts the note, in tests/core_standalone/chart_early_note_check.cpp

## Phase 5: User Story 3 - other notes outside their bars (P2)

**Independent test**: `mg_core_tests chart_early_note_check outside`

- [X] T009 [US3] Refuse every other outside note with "a note of lane L (pattern P) in section \"S\" starts at tick T, outside its bars 1..N", in src/mgl/chart_expand.cpp
- [X] T010 [P] [US3] Test `outside`: a LAYER `later=-1` copy of a late=0 note is refused naming lane, pattern, section and tick; the same layer under an early parent is refused, in tests/core_standalone/chart_early_note_check.cpp

## Phase 6: Polish and cross-cutting

- [X] T011 [P] Test `neighbours`: markers and lane events unchanged, a mute from bar 1 silences the early note, extract-and-write of section 2 keeps the MIDI bytes and the early note, in tests/core_standalone/chart_early_note_check.cpp
- [X] T012 [P] Add the byte-identity driver tests/cli/chart_early_note_bytes.cmake, the tests `chart.early_note` and `chart.early_note_fixtures_identical` in tests/cli/CMakeLists.txt, the honesty entry in tests/r6/end_user_paths/honesty-reasons.json and the dropped rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T013 [P] Document `chart.note.early_start` and where an early note belongs in docs/mgl/chart.md
- [X] T014 Build mg_core_tests and midigenesis; run `^chart\.early_note` and the chart neighbours (`^(chart\.|cli\.chart_|cli\.section_selectors|cli\.write_noop_overlap|cli\.edit_trace)`)
- [X] T015 Plant faults F1 (counted into the previous section), F2 (every outside note accepted) and F3 (remark left out), each caught by chart.early_note, and revert them (research.md)

## Dependencies

T001-T002 first (before table needs the old binary). T003-T004 before every story. US1, US2 and US3 touch the same bar
lookup in src/mgl/chart_expand.cpp and run in order; their tests [P] share one file but separate functions. T014 after
all code; T015 after T014.

## Implementation strategy

MVP is US1 (the lost songs are later-section cases). US2 and US3 complete the rule; the byte-identity run (T012, T014)
is part of the delivery, not after it.
