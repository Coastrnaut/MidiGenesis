---

description: "Task list for MG-667 (R6-005) registry-wide metric report engine and seed variance"
---

# Tasks: Registry-wide metric report engine and seed variance

**Input**: Design documents from `specs/667-mg-667-registry-wide-metric-report-engine-and-seed-vari/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/analyze-seeds.md, quickstart.md

**Tests**: required (preamble S5, constitution V). Named tests: `core.r6_registry_report`, `core.r6_seed_variance`,
`cli.r6_studio_analyze_seeds`. Each test task is written first and fails (does not build, or fails its assertion) before
the implementation it guards.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Capture the pre-feature legacy goldens: `midigenesis analyze --all` on tests/fixtures/musicxml/tempo_key_changes.mgproj and tests/fixtures/r6_export/planted.mgproj into tests/fixtures/r6_registry_report/legacy_analyze_all_*.json (byte-exact, `-text` in .gitattributes)
- [X] T002 Declare the engine API (RegistryReport, BootstrapSettings, SeedMetricStats, SeedRealisation, SeedVariance and their JSON writers) in include/midigenesis/analysis/registry_report.h, with empty definitions in src/analysis/registry_report.cpp that return wrong results, so the tests compile and fail

## Phase 2: Foundational

- [X] T003 Register the two core tests in tests/r6_registry_report.cmake (mg_core_tests programs, PASS_REGULAR_EXPRESSION "<name>: OK", every preset) and include it from tests/CMakeLists.txt with one line

## Phase 3: User Story 1 - Whole-registry report from one engine (P1)

**Goal**: one engine returns exactly one entry per registered metric; the legacy `analyze --all` uses it; no second path.

**Independent test**: `core.r6_registry_report` (scenarios 1-3, 5); legacy scenario 4 in `cli.r6_studio_analyze_seeds`.

- [X] T004 [US1] Write tests/core_standalone/r6_registry_report_check.cpp: for every testfx::metricReferenceFixtures() song plus an empty composition, count == registry_size == metricCount(), ids/order/family/kind equal metricRegistry(), known values identical to computeAllMetrics, unknown entries carry `"value": null` and `"raw": null` in registryReportToJson and are never 0; source scan of src/cli, src/cli_ws, src/mcp (argument: source dir) finds no `computeAllMetrics(` or `computeExtendedMetrics(` call, with a planted file under the work dir proving the scan detects a hit; print `registry_report: count=<n> registry=<n>` and `r6_registry_report_check: OK` (fails before T005)
- [X] T005 [US1] Implement registryReport and registryReportToJson in src/analysis/registry_report.cpp (schema `mg.registry_report.v1`, `interpretation` "diagnostic, not quality")
- [X] T006 [US1] Rewire `midigenesis analyze --all` in src/cli/main.cpp to `analysis::registryReport(c).values` (entry shape and metricCount unchanged)
- [X] T007 [US1] Build Release and run `ctest --preset windows-msvc-release -R "^core\.r6_registry_report$"`; commit

## Phase 4: User Story 2 - Seed variance through the studio CLI (P1)

**Goal**: `studio analyze seeds --spec PLAN --n N` reports per-metric known/unknown counts, mean, SD and bootstrap interval, deterministic.

**Independent test**: `core.r6_seed_variance` (scenarios 3-5, n bounds) and `cli.r6_studio_analyze_seeds` (scenarios 1, 2, 6, 7 and legacy 4).

- [X] T008 [P] [US2] Write tests/core_standalone/r6_seed_variance_check.cpp: values 1..5 give mean 3, sd sqrt(2.5), ci within [1,5] and identical on rerun; constant values give sd 0 and ci [v,v]; one known value gives mean v and sd/ci null; all unknown gives known 0, `unknown_all` true, mean/sd/ci null; NaN counts as unknown; seedVariance with n = 0 and n = 101 refused (`analysis.seeds.n`); a failing realisation is passed through with no partial result; seedVarianceToJson byte-identical on rerun and metric_count == registry_size; bootstrap settings echoed (seed 20261203, resamples 10000, level 0.95, quantile type7, statistic mean); print `r6_seed_variance_check: OK` (fails before T010)
- [X] T009 [P] [US2] Write tests/cli/studio/analyze_seeds/r6_studio_analyze_seeds.cmake (cmake -P): `studio analyze seeds --spec tests/fixtures/mgl/genres/pop.mgl --n 5 --clock 2026-01-01T00:00:00Z --seed 1 --json` twice on midigenesis_ws and once on midigenesis_studio_core: exit 0, identical bytes, equal to tests/fixtures/r6_registry_report/analyze_seeds_pop_n5.json; without --clock/--seed two runs give identical `result` text; negative cases `--n 0`, `--n 101`, `--n x`, no `--spec` (exit 2, `studio.usage.*`), missing file (exit 3), a `.mid` spec (exit 2), an invalid plan tests/fixtures/mgl/invalid file (exit 5) each with `"ok": false` and no `metrics`; legacy `midigenesis analyze --all` on the two mgproj fixtures equals the T001 goldens; the golden output contains no `Users`, drive letter path or directory separator in `spec.file` (FR-011); a `--dry-run` run gives the same `result`; print `r6_studio_analyze_seeds: OK`; register `cli.r6_studio_analyze_seeds` in tests/cli/CMakeLists.txt (Qt bin on PATH, TIMEOUT 600)
- [X] T010 [US2] Implement summarizeSeedValues, seedVariance and seedVarianceToJson in src/analysis/registry_report.cpp ("1 <= N <= 100"; known values only; sd n-1 when known >= 2; percentile bootstrap of the mean with RandomStream(seed) per metric and quantile7; null, never 0, for absent statistics)
- [X] T011 [US2] Implement the `analyze seeds` row in src/cli/studio_analyze_seeds.cpp (addAnalyzeSeedsCommand: params spec/n validation `studio.usage.spec`, `studio.usage.n`, `studio.usage.spec_format`; realise with ws::readLegacy(spec, Mgl, seed); result adds `spec: {file, sha256}` and `schema` `mg.analyze_seeds.v1`; exit codes {0,1,2,3,4,5}); declare it in src/cli/studio_core.h and call it from addBuiltinCommands in src/cli/studio_commands.cpp
- [X] T012 [US2] In src/cli/studio_core.cpp copy `--spec` and `--n` into params and let `--spec FILE` open the envelope song when neither `--project` nor `--input` is given
- [X] T013 [US2] Generate the golden tests/fixtures/r6_registry_report/analyze_seeds_pop_n5.json from the built midigenesis_studio_core, inspect it (118 metrics, seeds 1..5, no path, unknowns null), re-run cmake --preset windows-msvc, build Release and run the two US2 tests; commit

## Phase 5: Polish & Cross-Cutting

- [X] T014 [P] Document `analyze seeds` in docs/cli/studio-cli.md (command row, `--spec`/`--n`, error codes) pointing to docs/lab/engineering/rounds/round6/contracts/analyze-seeds.md
- [X] T015 Test-count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_registry_report|core\.r6_seed_variance|cli\.r6_studio_analyze_seeds)"` gives Total Tests: 3
- [X] T016 Run the named tests with `R6RX='^^(core\.r6_registry_report^|core\.r6_seed_variance^|cli\.r6_studio_analyze_seeds)'` (below normal, -j 8)
- [X] T017 Core-release build and tests: skipped in the slot (lead override B6; the gate builds and tests windows-msvc-core-release)
- [ ] T018 Merge main (commit at once), Release build, full Release ctest `ctest --preset windows-msvc-release -j 8 --timeout 900`; rerun load-related timeouts alone
- [ ] T019 Write evidence under .autonomy/evidence/MG-667/<utc>/ (golden JSON copy, registry_report count log, named-test log, full-suite log; each with command, exit code, log sha256 and revision; no user paths)
- [ ] T020 Checklist count 0: `grep -c "\- \[ \]" specs/667-mg-667-registry-wide-metric-report-engine-and-seed-vari/checklists/*.md` prints 0 for every file
- [ ] T021 Final report (preamble P9)

## Dependencies & Execution Order

- Phase 1 -> Phase 2 -> US1 (T004-T007) -> US2 (T008-T013; T010 needs T005's registryReport) -> Polish.
- US2 depends on the US1 engine; US1 is the MVP.

## Parallel Opportunities

- T008 and T009 touch different files and can be written together; T014 is independent of code.

## Implementation Strategy

MVP = US1 (engine + legacy rewiring + scan). Then US2 (aggregation + studio command + golden). Commit after every phase.
