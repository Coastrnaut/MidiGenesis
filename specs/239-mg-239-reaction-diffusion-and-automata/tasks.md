# Tasks: MG-239 Reaction-diffusion and automata

**Input**: `specs/239-mg-239-reaction-diffusion-and-automata/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-239`) and create `specs/239-mg-239-reaction-diffusion-and-automata/`

## Phase 2: Foundational (tests first)

- [X] T002 Write hand-written reference steps in `tests/unit/test_reaction_automata.cpp`: one Gray-Scott update of a 3-cell state, the first excitable wave on a 9-cell ring, rule-90 x(1), x(2) from a single live cell on 8 cells, one cyclic update of a 6-cell state with n = 3, coupled firing steps for period 4 (FR-001, SC-001)
- [X] T003 Add independent re-implementations in `tests/unit/test_reaction_automata.cpp`: real-arithmetic Gray-Scott (within 0.02 of full scale over 20 updates), excitable closed-form first wave, second-order ECA forward/backward exact recovery over 40 generations for every listed rule, cyclic "advance by at most one state", coupled replay (FR-001, SC-001)
- [X] T004 Add five contexts, generic checks (span, register, half-beat grid, velocity, distinct pitch, <= 4 notes per onset) (FR-007) and five mapping properties ("c0 in 0..N-1"; "pacemaker in 0..P-1, Tp = ceil(P / 2) + {0, 1, 2}"; "rule in {30, 90, 110, 150}"; "n in {3, 4, 5}"; "phases in 0..N-1, coupling in {1, 2}"), 5 x 5 seeds x 5 contexts with >= 2 distinct outputs, matrix vs the other four and `ca_rule30_rhythm`, `ca_rule90_texture`, `ca_rule110_melody`, `ca_rule184_pulse`, `life_texture`, `polyrhythm_layers` (FR-002..FR-006, FR-009, SC-002) in `tests/unit/test_reaction_automata.cpp`
- [X] T005 Add registry contracts (category `automata`, role Lead, version 1), typed errors (1 bar, span 11, > 8192 steps, unknown id) (FR-008), locked chords read only, baseline fingerprints (FR-010) in `tests/unit/test_reaction_automata.cpp`
- [X] T006 Build and record the failing build in `.autonomy/evidence/MG-239/red-phase-build.log` (exit code included)
- [X] T007 Declare constants, rule functions, `automataStrategy`, `registerReactionAutomataStrategies` in `include/midigenesis/generators/reaction_automata.h` per contracts/reaction-automata-api.md

## Phase 3: User Story 1 - Grids with reference steps (P1)

- [X] T008 [US1] Implement the five update rules and bounded runs in `src/generators/reaction_automata.cpp` (FR-001)

## Phase 4: User Story 2 - Mappings (P1)

- [X] T009 [US2] Implement grid, validation (`automata.infeasible`, `automata.budget`) and `ra_gray_scott_rhythm`, `ra_excitable_ring`, `ra_reversible_palindrome` in `src/generators/reaction_automata.cpp` (FR-002..FR-004, FR-007, FR-008)
- [X] T010 [US2] Implement `ra_cyclic_waves`, `ra_coupled_cells` in `src/generators/reaction_automata.cpp` (FR-005, FR-006)

## Phase 5: User Story 3 - Failures, provenance, history (P1)

- [X] T011 [US3] Append `ra::registerReactionAutomataStrategies(r)` in `src/generators/catalog.cpp`; `cli.catalog` -> `237 strategies` in `tests/CMakeLists.txt`; regenerate `docs/catalog` with `catalog_tool`; update counts in `docs/guides/engines.md`, `docs/guides/tutorial.md`, README.md line ~75 (FR-010)
- [X] T012 [US3] Add S095-S100 to `docs/research/sources.json`, `docs/research/source-register.md` (entries, totals, MG-239 row) and `docs/research/round2-musical-intelligence.md`; run `python -I scripts/research_check.py` (FR-010)
- [X] T013 [US3] Verify the `docs/catalog/fixtures.json` diff only adds `ra_*` entries and the count (SC-003)

## Phase 6: Polish and evidence

- [X] T014 Commit `feat(mg-239): ...` (no attribution lines)
- [X] T015 Debug/Release/core gates on the clean committed tree with logs, exit codes, test counts and notes in `.autonomy/evidence/MG-239/`

## Dependencies

Serial T001 -> T015; T002-T006 before T007-T010; T011 after all strategies; T015 after T014.

## Parallel opportunities

T012 (research docs) is independent of T008-T010 (disjoint files).

## Implementation strategy

MVP = rules + reference steps (US1), then mappings (US2), then integration, register and gates (US3).

## Phase 7: Convergence

- [X] T016 Assert in `tests/unit/test_reaction_automata.cpp` that the first Gray-Scott bar has at least one cell with v >= 512 for every ring size 4..16 and every seed cell c0, per spec Edge Cases (partial)
