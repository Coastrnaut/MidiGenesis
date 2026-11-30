# Tasks: MG-238 Dynamical systems research

**Input**: `specs/238-mg-238-dynamical-systems-research/`
**Tests**: required (constitution §V). Written first; red build recorded.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-238`) and create `specs/238-mg-238-dynamical-systems-research/`

## Phase 2: Foundational (tests first)

- [X] T002 Write independent numeric references in `tests/unit/test_dynamical_systems.cpp`: test-local RK4 at dt / 10 for Rössler and Thomas (40 samples, <= 1e-4), Thomas cyclic permutation bit-exact, Rössler equilibrium (<= 1e-9); Ikeda via std::complex (<= 1e-9, 20 iterates) and Jacobian determinant u^2 (central differences, 1e-5); tent periodic orbits (q 5: 2 -> 4; q 7: 2 -> 4 -> 6), formula 2p / 2q - 2p, real tent map (|x q - p| <= 1e-6, 20 steps); circle K = 0 rotation, strict monotonicity for K = 0.95, Omega 1/2 lock from theta 0; standard map K = 0 shear, determinant 1, independent implementation; quantiser boundaries (FR-001, SC-001)
- [X] T003 Add five contexts (D minor 4/4 60-91, E major 3/4, D minor 6/8, 12-semitone register 60-72, G major without harmony), generic checks (span, register, half-beat grid, velocity, distinct pitch and <= 2 notes per onset) (FR-008), six mapping properties searched over the seeded sets ("initial condition index 0..15"; "q in {11, 13, 19, 23, 25, 27, 29, 31}, p0 in 1..q-1"; "Omega in {0.30, 0.38, 0.42, 0.50, 0.58, 0.62}"; "K in {0.6, 0.97, 1.5}"), 6 x 5 seeds x 5 contexts with >= 2 distinct outputs, and the matrix against the other five and `rossler_melody`, `lorenz_two_voice`, `logistic_melody`, `tent_map_rhythm`, `henon_melody`, `poisson_onsets` (FR-002..FR-007, FR-010, SC-002) in `tests/unit/test_dynamical_systems.cpp`
- [X] T004 Add registry contracts (category `chaos`, role Lead, version 1, provenance "original"), typed errors (1 bar, span 11, > 8192 steps, unknown id) (FR-009), locked chords read only and baseline fingerprints (FR-011) in `tests/unit/test_dynamical_systems.cpp`
- [X] T005 Build and record the failing build in `.autonomy/evidence/MG-238/red-phase-build.log` (exit code included)
- [X] T006 Declare constants, types, system functions, `dynamicalStrategy`, `registerDynamicalSystemStrategies` in `include/midigenesis/generators/dynamical_systems.h` per contracts/dynamical-systems-api.md

## Phase 3: User Story 1 - Trustworthy systems (P1)

- [X] T007 [US1] Implement quantiser, RK4 flows (Rössler dt 0.02 / transient 500 / stride 10; Thomas dt 0.05 / 400 / 10), Ikeda (u 0.9, transient 100), exact tent map, circle lift, standard map and the initial-condition tables in `src/generators/dynamical_systems.cpp` (FR-001)

## Phase 4: User Story 2 - Bounded mappings (P1)

- [X] T008 [US2] Implement grid, zones, validation (`dynamical.infeasible`, `dynamical.budget`, `dynamical.diverged`) and `ds_rossler_spikes`, `ds_thomas_rotation`, `ds_ikeda_dynamics` in `src/generators/dynamical_systems.cpp` (FR-002..FR-004, FR-008, FR-009)
- [X] T009 [US2] Implement `ds_tent_rational_rhythm`, `ds_circle_map_lock`, `ds_standard_map_two_voice` in `src/generators/dynamical_systems.cpp` (FR-005..FR-007)

## Phase 5: User Story 3 - Failures, provenance, history (P1)

- [X] T010 [US3] Append `dyn::registerDynamicalSystemStrategies(r)` in `src/generators/catalog.cpp`; `cli.catalog` -> `232 strategies` in `tests/CMakeLists.txt`; regenerate `docs/catalog` with `catalog_tool`; update counts in `docs/guides/engines.md`, `docs/guides/tutorial.md`, README.md line ~75 (FR-011)
- [X] T011 [US3] Add S088-S094 to `docs/research/sources.json` and `docs/research/source-register.md` (entries, totals, MG-238 feature-map row) and an implementation-time source section in `docs/research/round2-musical-intelligence.md`; run `python -I scripts/research_check.py` (FR-011, research.md)
- [X] T012 [US3] Verify the `docs/catalog/fixtures.json` diff only adds `ds_*` entries and the count line (SC-003)

## Phase 6: Polish and evidence

- [X] T013 Debug/Release/core gates with logs, exit codes, test counts and notes in `.autonomy/evidence/MG-238/`
- [X] T014 Commit `feat(mg-238): ...` (no attribution lines)

## Dependencies

Serial T001 -> T012, then T014 (feature commit), then T013 (the gate runs on the committed, clean tree); T002-T005 before T006-T009; T010 after all strategies.

## Parallel opportunities

T011 (research docs) is independent of T007-T009 (disjoint files); otherwise one module, one test file.

## Implementation strategy

MVP = systems + numeric references (US1), then mappings (US2), then integration, register and gates (US3).

## Phase 7: Convergence

- [X] T015 Document in `specs/238-mg-238-dynamical-systems-research/spec.md` Edge Cases that a Rossler spike is omitted when the upper zone holds no chord tone (chord sets sparser than a triad), as implemented in `src/generators/dynamical_systems.cpp` per US2/AC1 (unrequested)
