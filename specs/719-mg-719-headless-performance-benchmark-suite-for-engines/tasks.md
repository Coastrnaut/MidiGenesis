# Tasks: Headless performance benchmark suite (MG-719)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/bench.md](contracts/bench.md), [data-model.md](data-model.md)
**Tests**: named tests first: `cli.r6_bench_smoke`, `governance.r6_bench_report_schema`.

## Phase 1: Setup

- [x] T001 Register `governance.r6_bench_report_schema` (program r6_bench_report_schema_check, mg_core_tests) in tests/core/CMakeLists.txt and `cli.r6_bench_smoke` (RUN_SERIAL, LABELS bench, TIMEOUT 900) in tests/cli/CMakeLists.txt; add MG_BUILD_PRESET compile definition to mg_studio_cli in src/CMakeLists.txt

## Phase 2: Foundational

- [x] T002 Publish the report schema docs/lab/engineering/rounds/round6/bench/schema.md and bench-report.schema.json (`mg.bench.v1`: "samples >= 2; warmup 0..10; iterations 2..100; build_type other than Release => comparable false and a warning")

## Phase 3: User Story 1 - Benchmark the stages (P1)

**Independent test**: `cli.r6_bench_smoke`

- [x] T003 [US1] Write tests/r6/bench/bench_smoke_check.cpp (runs midigenesis_ws three times, checks stages, engines, host, exit codes 2/3/5, merge summary, no path; no timing assertion)
- [x] T004 [US1] Implement src/cli/studio_bench.cpp: synthetic song per cell, the 6 stages and the engine table, statistics (median, nearest-rank p95, 1000-resample bootstrap CI seeded 20261203), outcome ok|stage_failed; declare addBenchCommand in src/cli/studio_core.h and call it from src/cli/studio_commands.cpp
- [x] T005 [US1] Catalog record (closed params schema, output schema, fast examples) and regenerate docs/lab/reference/cli/command-catalog.md

## Phase 4: User Story 2 - Invocation-level medians (P1)

- [x] T006 [US2] Merge in src/cli/studio_bench.cpp: read and check earlier reports (studio.io.bench_merge 3, studio.validation.bench_merge 5), summary per cell/stage and per engine

## Phase 5: User Story 3 - Labelling and privacy (P1)

**Independent test**: `governance.r6_bench_report_schema`

- [x] T007 [US3] Host/build metadata, comparable, Debug warning, load note, peak working set in src/cli/studio_bench.cpp
- [x] T008 [US3] Write tests/r6/bench/bench_report_schema_check.cpp (committed report valid; doctored copies: missing stage, missing host, one sample, Debug comparable, a path, each fails) and commit tests/r6/bench/smoke-report.json from a Release smoke run

## Phase 6: Polish

- [x] T009 Docs: docs/cli/README.md one-line entry for `studio bench run`; evidence under .autonomy/evidence/MG-719/
- [x] T010 Run both named tests plus the catalog tests (core.r6_studio_catalog_schema, governance.r6_studio_catalog_docs, governance.r6_studio_catalog_covers_entries, cli.r6_studio_help_json, cli.r6_studio_catalog_sufficiency)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005; T006 and T007 after T004; T008 after T007; T009, T010 last.

## Phase 7: Convergence

- [x] T011 Check in governance.r6_bench_report_schema that a report with a failed stage (ok false, error code, outcome stage_failed, the stage named in failed_stages) is accepted by the schema and the rules, and that outcome ok with a failed stage is caught, per US1/AC2 (partial)
