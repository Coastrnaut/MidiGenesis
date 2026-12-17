# Tasks: Song factory brief builder and brief pool (MG-3653)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md
**Tests**: requested (core.factory_brief, cli.factory_pool)

## Phase 1: Setup

- [ ] T001 Declare the factory brief types and API (FactoryBrief, BriefRequest, Problem, buildBrief, briefToJson, briefFromJson, briefHash, makePool, checkPool) in include/midigenesis/orchestration/factory_brief.h

## Phase 2: Foundational

- [ ] T002 Implement splitmix64, the per-profile data tables (funk@1 tempo 76-130, industrial_metal@1 tempo 80-180, metres "4/4 3/4 5/4 6/8 7/8 12/8", families, densities "sparse|medium|large", form shapes, title words, surprise and ending templates written for the product) and the lane and mode lookup through ai::brief::findProfile in src/orchestration/factory_brief.cpp
- [ ] T003 Implement the field validators of FR-002 (swing "50 or 54-62", 50 for 6/8 and 12/8; grid "num*16/den steps from XxOogh-."; hook "3-5 notes, steps 1-16, octave 1-7, in scale"; form "3-12 sections, bars 1-32"; texts "1-200 chars") , a short banned-name guard for titles, surprise and ending (FR-005), and canonical JSON plus sha256 in src/orchestration/factory_brief.cpp

## Phase 3: User Story 1 - Typed request to full brief (P1)

**Independent test**: a request with tempo 102 gives a full brief with exactly 12 derived fields.

- [ ] T004 [US1] Implement buildBrief in the fill order of FR-004 (metre, swing, tempo, scale, family, front_lanes, riff_grid, hook, form, title, surprise, ending) with refusal `factory.brief_range` in src/orchestration/factory_brief.cpp
- [ ] T005 [US1] Implement `midigenesis factory brief` (options of FR-013, --out refuses an existing file with `factory.exists`, atomic write) in src/cli/factory_cli.cpp, dispatch it in src/cli/main.cpp and add it to the midigenesis target in src/CMakeLists.txt
- [ ] T006 [P] [US1] Write the core test for derivation, range refusals and 7/8 grid length in tests/core/test_factory_brief.cpp, registered as core.factory_brief in tests/core/CMakeLists.txt

## Phase 4: User Story 2 - Pool and check (P1)

**Independent test**: a 50-brief pool passes the check; each planted fault is refused with its code.

- [ ] T007 [US2] Implement makePool (seeds mix(pool seed, n), unique titles, no near pockets, 64 re-draws, `factory.pool_exhausted`) and checkPool (codes pool_schema, pool_missing, pool_range, pool_duplicate, pool_hash; brief 0 for the pool) in src/orchestration/factory_brief.cpp
- [ ] T008 [US2] Implement `factory pool` and `factory check-pool` (16 MiB cap, exit 3/4/5) in src/cli/factory_cli.cpp
- [ ] T009 [P] [US2] Add planted bad pools (one per code, plus a near-duplicate pocket by rotation) and a 1000-brief pass to tests/core/test_factory_brief.cpp
- [ ] T010 [US2] Write tests/cli/factory_pool.cmake (pool, check pass, planted faults refused with codes and brief numbers, overwrite refused) registered as cli.factory_pool in tests/cli/CMakeLists.txt

## Phase 5: User Story 3 - Determinism (P2)

- [ ] T011 [US3] Assert byte-identical briefs and pools for the same seed and different pools for different seeds in tests/core/test_factory_brief.cpp and tests/cli/factory_pool.cmake

## Phase 6: Polish

- [ ] T012 Document `midigenesis factory brief|pool|check-pool` in docs/cli/README.md
- [ ] T013 Build through the build token and run the targeted tests (core.factory_brief, cli.factory_pool, the cli tests touched by main.cpp: cli.help*)

## Dependencies

T001 → T002 → T003 → T004 → T005/T006 → T007 → T008/T009 → T010 → T011 → T012 → T013. US1 is the MVP.

## Phase 7: Parity additions (owner decision 200, lead)

- [ ] T014 [US2] Implement importPool (FR-014: 13 columns, `origin: imported`, lane numbers through the dialect order, SWING NN, hook/form text, `factory.import` naming the line) and `factory import` in src/orchestration/factory_brief.cpp and src/cli/factory_cli.cpp
- [ ] T015 [US2] Implement the versioned name guard (FR-015, names@1, whole-word match over title, family, hook text, form text, surprise, ending; `factory.pool_names_artist`) in src/orchestration/factory_brief.cpp
- [ ] T016 [US2] Cover import, imported range rules and the name guard in tests/core/test_factory_brief.cpp and tests/cli/factory_pool.cmake
