# Tasks: Recurrence by transposed sequence operator, variety-safe (MG-3643)

**Input**: specs/3643-mg-3643-recurrence-sequence-operator/ (spec.md, plan.md, data-model.md, contracts/)
**Tests**: requested by the spec (FR-009..FR-011).

## Phase 1: Setup

- [X] T001 Create header include/midigenesis/generators/sequence_recurrence.h declaring `mg::gen::seqrec::registerSequenceRecurrenceStrategies(GeneratorRegistry&)`

## Phase 2: Foundational

- [X] T002 Add the units for `seq_step` (scale degrees), `ascending` (switch 0/1), `statements` (count (statements per phrase)), `statement_beats` (beats), `variety` (count (distinct interval sizes)) in src/generators/catalog_units.inc
- [X] T003 Register the family from `registerBuiltinStrategies` in src/generators/catalog.cpp (one include, one call after the transition family)

## Phase 3: User Story 1 - in-key varied sequence (P1, MVP)

**Independent test**: `catalog.mg3643_seq_recurrence_in_key`.

- [X] T004 [US1] Implement the cell draw in src/generators/sequence_recurrence.cpp: 5 degree offsets, d0=0, consecutive offsets differ by 1..4 degrees (signed); valid when no zero semitone interval and exactly `variety` distinct |interval| sizes; up to 64 seeded draws, then a fixed fallback table per variety
- [X] T005 [US1] Implement phrase placement and statement realisation in src/generators/sequence_recurrence.cpp: base degree centring the phrase's tonal realisation in [low, high] (ties lower); statement k at base + dir*seq_step*k; exact transposition when in scale and register with first note within 2 semitones of the tonal first note (nearest, then equal to tonal shift, then lower); else tonal; octave moves; refusal `seq_recurrence.register`
- [X] T006 [US1] Implement rhythm (four notes of span/8, one of span/2, span = statement_beats beats), velocities 90/80, clipping of onsets and durations at the span end in src/generators/sequence_recurrence.cpp
- [X] T007 [US1] Write the in-key case (seeds 1..5; every parameter at min, default, max; scale, register, 5-note statements, cell variety, real/tonal rule) in tests/core_standalone/seq_recurrence_check.cpp and register `catalog.mg3643_seq_recurrence_in_key` in tests/catalog/CMakeLists.txt

## Phase 4: User Story 2 - recurrence up, entropy guarded (P1)

**Independent test**: `catalog.mg3643_seq_recurrence_fixtures`.

- [X] T008 [P] [US2] Write three synthetic dev fixtures (`start duration pitch velocity` per line, catalogue fixture context, 8 bars) in tests/catalog/seq_recurrence/{stepwise,arch_leaps,wide}.notes
- [X] T009 [US2] Write tests/catalog/seq_recurrence/README.md naming the research slot tests/catalog/seq_recurrence/research/ (used as given) and the measured results
- [X] T010 [US2] Write the fixtures case in tests/core_standalone/seq_recurrence_check.cpp: splice the operator (default params, seeds 1..5) into bars 5..8, compute melody.motif_recurrence and melody.interval_entropy via analysis::computeMetrics on the lane's top line; require gain > 0 and drop <= 0.2; also run every *.notes in research/; register `catalog.mg3643_seq_recurrence_fixtures`

## Phase 5: User Story 3 - contract, matrix, replay (P2)

**Independent test**: `catalog.mg3643_seq_recurrence_replay`, `catalog.f08_params`, `catalog.f09_matrix`.

- [X] T011 [US3] Write the replay case (seeds 1..3, two runs each, pinned fingerprints) in tests/core_standalone/seq_recurrence_check.cpp and register `catalog.mg3643_seq_recurrence_replay`
- [X] T012 [US3] Regenerate tests/catalog/fixtures.json and the catalogue reference page with `catalog_tool fixtures ROOT`; check that only the new id is added
- [X] T013 [US3] Regenerate tests/catalog/metadata.json (`catalog_metadata_tool metadata-write ROOT`), tests/catalog/parameter-contracts.tsv (`catalog_verify_tool params - ROOT --write`) and tests/catalog/verification-matrix.json (`catalog_verify_tool matrix ROOT --write`)
- [X] T014 [US3] Regenerate catalogue/MCP goldens with cmake/goldens_update.cmake (CLASS=mcp,catalogs) and tests/resources/generated/mcp/tool-catalog.md if it changes

## Phase 6: Polish

- [ ] T015 Run the targeted tests (`mg3643`, `^catalog\.`, generators/MCP areas, agent-ninja-product) after `git merge origin/cand/gate-1217`, fix failures
- [X] T016 Record fixture results in tests/catalog/seq_recurrence/README.md and push feat/mg-3643-seq-recurrence

## Dependencies

T001-T003 before US1; US1 (T004-T006) before T007, T010, T011; T008 parallel to US1; T012-T014 after the engine is final; T015-T016 last.

## Implementation strategy

MVP = US1; then US2 (the guard that justifies the feature); then governance snapshots in one regeneration pass.
