# Tasks: MG-241 Stochastic phrase design

**Input**: `specs/241-mg-241-stochastic-phrase-design/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-241`) and create `specs/241-mg-241-stochastic-phrase-design/`

## Phase 2: Foundational (tests first)

- [X] T002 Write sampler oracles in `tests/unit/test_stochastic_phrases.cpp` for the weighted draw; 5-state feasibility example by hand and by exhaustive enumeration, sampled paths satisfy all constraints; impossible constraints (one step to an unreachable target; empty target set) -> `stochastic.infeasible` (FR-001, SC-001)
- [X] T003 Add statistical/exact checks in `tests/unit/test_stochastic_phrases.cpp`: 20 000 grammar strings (language membership, probabilities 1/3, 1/6, 1/6, 1/12, 1/4 and 1/2, 1/2 within 0.02), renewal weights "{4, 3, 2, 1}, {1, 4, 1, 2}, {0, 3, 3, 2}" and duration weights "{3, 1, 2}" within 0.02 with zero weights never drawn, persistence 0.75 +- 0.02 and single steps, reflection at edges (FR-001, SC-001)
- [X] T004 Add contexts, generic checks (span, register, diatonic, grid, monophonic, velocity) (FR-007), five structural properties per spec US2, 5 x 5 seeds x 5 contexts with >= 2 distinct outputs, matrix vs the other four and `random_walk_melody`, `markov_order1`, `poisson_onsets`, `brownian_bridge_melody`, `chord_tone_weighted`, `is_prime_gap_rhythm` (FR-002..FR-006, FR-009, SC-002) in `tests/unit/test_stochastic_phrases.cpp`
- [X] T005 Add registry contracts (category `stochastic`, role Lead), typed errors (1 bar, span 11, > 8192 steps, unknown id) (FR-008), locked chords read only, baseline (FR-010) in `tests/unit/test_stochastic_phrases.cpp`
- [X] T006 Build and record the failing build in `.autonomy/evidence/MG-241/red-phase-build.log` (exit code included)
- [X] T007 Declare samplers, fixtures and strategy entry points in `include/midigenesis/generators/stochastic_phrases.h` per contracts/stochastic-phrases-api.md

## Phase 3: User Story 1 - Samplers (P1)

- [X] T008 [US1] Implement `sampleWeighted`, `stepModel`, `backwardFeasible`, `sampleConstrained`, renewal distributions, `correlatedWalk`, `sampleGrammar`, chord-tone durations in `src/generators/stochastic_phrases.cpp` (FR-001; no transition-probability matrix)

## Phase 4: User Story 2 - Strategies (P1)

- [X] T009 [US2] Implement grid/validation and `sp_constrained_first_order`, `sp_renewal_rhythm`, `sp_correlated_walk` in `src/generators/stochastic_phrases.cpp` (FR-002..FR-004, FR-007, FR-008)
- [X] T010 [US2] Implement `sp_weighted_grammar` ("requires P >= 8") and `sp_duration_conditioned` in `src/generators/stochastic_phrases.cpp` (FR-005, FR-006)

## Phase 5: User Story 3 - Failures, provenance, history (P1)

- [X] T011 [US3] Append `sph::registerStochasticPhraseStrategies(r)` in `src/generators/catalog.cpp`; `cli.catalog` -> `247 strategies` in `tests/CMakeLists.txt`; regenerate `docs/catalog`; update counts in `docs/guides/engines.md`, `docs/guides/tutorial.md`, README.md line ~75 (FR-010)
- [X] T012 [US3] Add S106-S109 to `docs/research/sources.json`, `docs/research/source-register.md` and `docs/research/round2-musical-intelligence.md`; run `python -I scripts/research_check.py` (FR-010, US3.3)
- [X] T013 [US3] Verify the `docs/catalog/fixtures.json` diff only adds `sp_*` entries and the count, and that no data file was added (SC-003, FR-010)

## Phase 6: Polish and evidence

- [X] T014 Commit `feat(mg-241): ...` (no attribution lines)
- [X] T015 Debug/Release/core gates on the clean committed tree with logs, exit codes, test counts and notes in `.autonomy/evidence/MG-241/`

## Dependencies

Serial T001 -> T015; T002-T006 before T007-T010; T011 after all strategies; T015 after T014.

## Parallel opportunities

T012 (research docs) is independent of T008-T010.

## Implementation strategy

MVP = samplers with oracles (US1), then strategies (US2), then integration, register and gates (US3).

## Phase 7: Convergence

- [X] T016 Assert in `tests/unit/test_stochastic_phrases.cpp` that `sp_weighted_grammar` fails with `stochastic.infeasible` in a 12-semitone register holding seven scale pitches (D minor, 61-73) while the other four strategies succeed, per spec US3.1 (partial)
