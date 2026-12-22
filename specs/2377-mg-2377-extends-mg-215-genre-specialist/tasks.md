# Tasks: Style ranking change check (MG-2377)

**Input**: Design documents from `specs/2377-mg-2377-extends-mg-215-genre-specialist/`
**Tests**: this feature is a test addition (backlog.r8_104.ac01 with a planted variant).

## Phase 1: Setup

- [X] T001 Write RESUME.md in specs/2377-mg-2377-extends-mg-215-genre-specialist/RESUME.md

## Phase 2: User Story 1 - the style ranking follows my change (P1)

**Independent test**: backlog.r8_104.ac01 passes; backlog.r8_104.ac01_planted fails its oracle.

- [X] T002 [US1] Fixture and target choice in tests/core_standalone/genre_ranking_change_check.cpp: original MGL song, the first profile after the best match "whose tempo range excludes the song's tempo" with a tempo candidate; fail loudly when none
- [X] T003 [US1] Oracle in tests/core_standalone/genre_ranking_change_check.cpp: stage and approve as the person; promised score equals the new ranking's score and exceeds the old; full ranking holds each profile once, ordered by score with catalog-order ties; review lists its first five; list and JSON agree; every order change explained by score; two requested profiles give the same ranking and different targets
- [X] T004 [US1] Modes `ranking` and `ranking-planted` (pre-change ranking shown after the change) in tests/core_standalone/genre_ranking_change_check.cpp

## Phase 3: Polish

- [X] T005 Register backlog.r8_104.ac01 and ac01_planted in tests/agent_insight.cmake and 2 rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T006 Build mg_core_tests and run `-R "^(backlog\.r8_104\.|test_orch_genre)"`; record in RESUME.md

## Dependencies

T001, then T002-T004 (one file), then T005-T006.

## Parallel example

None.

## Implementation strategy

One story, one build.
