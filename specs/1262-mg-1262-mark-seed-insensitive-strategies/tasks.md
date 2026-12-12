# Tasks: Mark seed-insensitive strategies (MG-1262)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/seed-sensitivity.md](contracts/seed-sensitivity.md)

## Phase 1: Setup

- [ ] T001 Group note: the lab report change is regenerated into docs/lab/cycles/ once with MG-1261/1265/1272

## Phase 2: Foundational

- [ ] T002 Declare `std::optional<bool> measureSeedSensitivity(const GeneratorRegistry& reg, const std::string& id, const StrategyInput& in)` in include/midigenesis/generators/math.h (true = seeds 1 and 2 give different catalog fingerprints, false = same, nullopt = either run refused)
- [ ] T003 Implement it in src/generators/catalog.cpp with `reg.run(id, in, RandomStream(1))` and `RandomStream(2)`

## Phase 3: User Story 1 - describe line (P1)

**Independent test**: `cli.catalog_seed_sensitive`.

- [ ] T004 [US1] Print `seed_sensitive=true|false|unknown` after the seed-policy lines in `cmdCatalog` (src/cli/main.cpp), measured on `catalogFixtureInput(s)`
- [ ] T005 [US1] Register CTest `cli.catalog_seed_sensitive` in tests/cli/CMakeLists.txt: a cmake -P script runs `midigenesis catalog catalan_contour` (expects `seed_sensitive=false`) and `midigenesis catalog contour_arch` (expects `seed_sensitive=true`) in tests/cli/catalog_seed_sensitive.cmake

## Phase 4: User Story 2 - lab report (P1)

**Independent test**: `catalog.lab_seed_sensitive`.

- [ ] T006 [US2] Add `std::map<std::string, std::optional<bool>> seedSensitivity` to `LabReport` (include/midigenesis/generators/discovery_lab.h); in `runLabCycle` measure each pick once with `labCandidateInput(info, role, bars, defaults)` (src/generators/discovery_lab.cpp)
- [ ] T007 [US2] JSON `seedSensitivity` (true/false/"unknown", sorted by id) and Markdown line "Seed-insensitive strategies (seeds 1 and 2 give the same notes with default parameters): ..." or "none" after the Batch table
- [ ] T008 [US2] `lab_tool seed-sensitive` in tests/tools/lab_tool.cpp: real routine on `catalan_contour` (false) and `contour_arch` (true) on catalog fixture input; a registry copy with test strategy `planted_seed_blind` (same two notes for every seed) must measure false; an always-true stand-in must be reported as a defect on the planted strategy; the c04 replay must list `catalan_contour` false and cover every strategy; exit 0/1
- [ ] T009 [US2] Register CTest `catalog.lab_seed_sensitive` in tests/catalog/CMakeLists.txt

## Phase 5: Polish

- [ ] T010 Regenerate committed cycles (group step); run `cli.catalog_describe_limits`, `cli.catalog_seed_sensitive`, `catalog.lab_seed_sensitive`, `catalog.discovery_lab`; record results in specs/1262-.../evidence.md

## Dependencies

T002-T003 first; US1 (T004-T005) and US2 (T006-T009) are independent of each other ([P] across stories: different files except the shared routine); T010 last.

## Implementation strategy

MVP = US1 (describe line); US2 adds the lab report fields.
