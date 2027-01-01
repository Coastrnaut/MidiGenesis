# Tasks: MG-2309 Between-plan and between-seed distance in the seed variation report

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/analyze-seeds-compare.md](contracts/analyze-seeds-compare.md)

**Feature test regex**: `^backlog\.r8_036\.ac01(_cli|_planted)?$`
**Regression regex**: `^(core\.r6_seed_variance|cli\.r6_studio_analyze_seeds|core\.r6_studio_catalog_|governance\.r6_cli_parity|governance\.interface_index|core\.diversity_descriptor_rule)`

**Splits**: none (about 2.5 h). A GUI view would be a studio window slot split.

**Planted faults** (mode `planted`, test `backlog.r8_036.ac01_planted`, PASS `seed_plan_distance_check planted: OK [(]5 rejected[)]`):
1. the report without `distance_comparison` (the passed MG-085/MG-667 state the ledger names);
2. a same-plan pair counted as between_plan;
3. an unknown pair counted as distance 0;
4. a pooled mean that is not the mean of its known pairs;
5. the difference with its sign flipped.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Create `tests/core_standalone/seed_plan_distance_check.cpp` with modes `ac01` and `planted` and a validator `checkComparison(const Json&)` that both modes use (pair kinds by plan index, counts, unknown handling, means to 1e-12, sign of the difference)
- [ ] T002 Register in `tests/registry_report.cmake` beside `core.r6_seed_variance`: `mg_test_program(mg_core_tests seed_plan_distance_check core_standalone/seed_plan_distance_check.cpp)`, link `mg_core`, tests `backlog.r8_036.ac01` (PASS `seed_plan_distance_check ac01: OK`) and `backlog.r8_036.ac01_planted` (PASS above); re-run `cmake --preset windows-msvc-ninja`

## Phase 2: Foundational

- [ ] T003 Create `include/midigenesis/analysis/seed_plan_distance.h` (Qt-free) with `struct PlanSongs { std::string file; std::string sha256; std::vector<std::uint64_t> seeds; std::vector<Composition> songs; };`, `inline constexpr int kMaxComparedSongs = 64;`, `inline constexpr const char* kSeedPlanDistanceStatement` (text of plan.md) and `Result<Json> seedPlanDistanceJson(const std::vector<PlanSongs>& plans);`

## Phase 3: User Story 1 - See whether plans or seeds make the songs differ (P1)

**Independent test**: `backlog.r8_036.ac01`, `backlog.r8_036.ac01_cli`

- [ ] T004 [US1] Implement `seedPlanDistanceJson` in `src/analysis/seed_plan_distance.cpp` (picked up by the glob of `src/CMakeLists.txt` line 19): refuse fewer than 2 plans, seed lists that differ, or more than `kMaxComparedSongs` songs with `analysis.seeds.compare`; fingerprint each song once with `invariantFingerprint(song, 4, FingerprintVoices::Top)` (`include/midigenesis/analysis/diversity.h` line 52)
- [ ] T005 [US1] In the same file, build `pairs` in fixed order (within a plan seed a < seed b as `between_seed`; plan i < plan j, every seed a with every seed b as `between_plan`), distance from `compareFingerprints(...).distance`, `null` when `known` is false
- [ ] T006 [US1] In the same file, build groups `{pairs, unknown, mean, min, max}` (`mean`/`min`/`max` null when no known pair): `between_seed.per_plan`, `between_seed.pooled`, `between_plan.per_pair`, `between_plan.pooled`; `difference` = pooled between_plan mean minus pooled between_seed mean, null when either is null; top keys `distance` "invariant_fingerprint", `version` "1", `unit_steps` 4, `voices` "top", `statement`, `seeds`, `plans` [{file, sha256}]
- [ ] T007 [US1] Mode `ac01` in `seed_plan_distance_check.cpp`: plan A seeds 1..3 = one 12-note melody with one different note per seed, plan B seeds 1..3 = a melody sharing no 4-step unit with A; expect 3 + 3 between_seed and 9 between_plan pairs, every between_plan distance 1, means equal to the mean of their pairs to 1e-12, difference > 0; a 3-note song gives an unknown pair (counted in `unknown`, not in the mean); one seed gives between_seed mean null and difference null; 2 plans x 33 seeds is refused
- [ ] T008 [US1] In `src/cli/studio/studio_analyze_seeds.cpp`, parse param `compare` (comma-separated) and check in this order, all before `seedVariance` runs: (1) more than 7 entries is `studio.usage.compare` "--compare takes at most 7 plans"; (2) each must pass `ws::legacyFormatForPath` as MGL (else `studio.usage.spec_format`); (3) an entry equal to `spec` or repeated is `studio.usage.compare`; (4) (entries + 1) x N over 64 is `studio.usage.compare`
- [ ] T009 [US1] In the same file, keep the first plan's songs by having the existing `realise` lambda (lines 49-56) also push `read->envelope.score` into a captured `std::vector<Composition>` (`seedVariance` keeps no songs), realise every compared plan with the same `ws::readLegacy(path, ws::LegacyFormat::Mgl, seed)` for seeds 1..N (a read error returned unchanged), call `seedPlanDistanceJson` and set `j["distance_comparison"]` after `j["spec"]` only when `compare` was given
- [ ] T010 [US1] In `analyzeSeedsCatalog()` add `"compare": {"type": "string", "minLength": 1, "maxLength": 32768, "description": "other MGL plans to compare, comma-separated, 1..7"}` to the closed params schema and an optional `distance_comparison` object to the output schema; row text in `addAnalyzeSeedsCommand` gains ` [--compare PLAN,...]`
- [ ] T011 [US1] Create `tests/cli/studio/analyze_seeds/seed_plan_distance.cmake` and register `backlog.r8_036.ac01_cli` in `tests/cli/CMakeLists.txt` after `cli.r6_studio_analyze_seeds` (line 1052, same `if(TARGET midigenesis_ws ...)` guard and environment; PASS `seed_plan_distance ac01_cli: OK`): run `studio analyze seeds --spec <fixtures>/mgl/genres/pop.mgl --n 3 --compare <fixtures>/mgl/genres/rock.mgl --clock 2026-01-01T00:00:00Z --seed 1 --json`; check pair counts 3, 3, 9, pooled means equal to the mean of the listed known pairs to 1e-9, the result with `distance_comparison` removed equal to the same run without `--compare`; exit 2 for `--compare` = the spec, the same plan twice, 8 entries (rock.mgl repeated, message "at most 7 plans"), a `.mid` entry (`studio.usage.spec_format`), `--n 40` with one other plan; exit 3 for a missing plan file

## Phase 4: Polish

- [ ] T012 Mode `planted` in `seed_plan_distance_check.cpp`: apply the five planted faults to copies of the `ac01` report and print `seed_plan_distance_check planted: OK (5 rejected)` only when `checkComparison` rejects each
- [ ] T013 Regenerate `tests/resources/generated/reference/cli/command-catalog.md`, `cli-reference.md` and `tests/cli/studio/parity/parity-map.json` with their existing generators; update the `studio analyze seeds` row of `docs/cli/README.md` (line 3201)
- [ ] T014 Build through the build token and run the feature regex (3 pass) and the regression regex (green); run `ctest --preset agent-ninja-product` because tests/ and CMake files changed; no registry row, metric or CHART input changes

## Dependencies

T001-T003 first; T004-T006 before T007 and T009; T008-T010 in one file in order; T011 after T010; T012 after T007; T013-T014 last.

## Parallel examples

- T003 beside T001-T002.
- T008 (CLI checks) beside T004-T006 (core).

## Implementation strategy

One increment: core function and its test first (T003-T007), then the CLI option (T008-T011), then the planted faults and generated references.

## Phase 5: Convergence

- [ ] T015 Record an `mg_ledger wording` note that FR-005's "its schema" means the answer's schema id `mg.analyze_seeds.v1` and the answer without `--compare`; the catalog record gains the optional `compare` param and optional `distance_comparison` output as T010 asks (no FR/SC id changes) per FR-005 (contradicts)
- [ ] T016 In `tests/cli/studio/analyze_seeds/seed_plan_distance.cmake`, check that the `--compare` run writes nothing: the plan folder's file list and the files' SHA256 before and after the run are equal, and `${WORK}` holds only the files the test itself wrote per FR-006 (partial)
