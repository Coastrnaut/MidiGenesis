# Implementation Plan: Registry-wide metric report engine and seed variance

**Branch**: `feat/mg-667-registry-report` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/667-mg-667-registry-wide-metric-report-engine-and-seed-vari/spec.md`

## Summary

One Qt-free mg_core engine owns every registry-wide metric report: `registryReport(composition)` evaluates every
registered metric (118 on fc24fa1b and on the current main) with its family, kind and unknown status, and a
seed-variance aggregation regenerates N seeds of a generator spec and reports per-metric known/unknown counts, mean,
sample SD and a 95% percentile bootstrap interval of the mean. The legacy `midigenesis analyze --all` (widened in
Round 5, paper/code mismatch item 13) is rewired to the engine with byte-identical output. The only new command is
`studio analyze seeds --spec <MGL plan> --n N` in the R6-061 studio family (file `src/cli/studio_analyze_seeds.cpp`,
collected by the `studio_*.cpp` glob). `studio analyze --all` is not built here (R6-069 exposes this same engine later).

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), CMake scripts for the CLI test.

**Primary Dependencies**: existing mg_core analysis (metric registry `src/analysis/metric_registry.cpp`,
`computeAllMetrics`, `quantile7` in paired_stats, `RandomStream` in core/random.h), mg_studio_cli (R6-061 command table),
workspace legacy import (`readLegacy`) for realising an MGL plan with a seed.

**Storage**: none (no file written; the command reads only the spec file).

**Testing**: CTest. `core.r6_registry_report` and `core.r6_seed_variance` are mg_core_tests programs (Qt-free, every
preset); `cli.r6_studio_analyze_seeds` is a CMake script test driving `midigenesis_ws`, `midigenesis_studio_core` and
`midigenesis` (full presets only).

**Target Platform**: Windows x64 native.

**Project Type**: library (mg_core) plus CLI command.

**Performance Goals**: `--n 5` on the pop fixture completes in well under the 600 s CTest timeout (measured in the
evidence log); N is capped at 100.

**Constraints**: mg_core Qt-free and I/O-free in the engine; offline, zero outbound connections, no file written; no
personal path in output (spec file name and sha256 only); no new exit code.

**Scale/Scope**: 118 metrics x N <= 100 seeds; bootstrap 10,000 resamples per metric.

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native Windows toolchain | MSVC + CMake only, C++ engine, CMake-script test (C++-first rule, no Python tooling) | pass |
| II Local-first, offline, deterministic core | engine in mg_core, no Qt, no I/O, no network; fixed bootstrap seed; byte-identical output | pass |
| III Modular engines | one engine reused by the legacy command, the studio command and later R6-069 | pass |
| IV Verified MIDI correctness | realisations use the existing MGL compile path; score hash per seed recorded | pass |
| V Test-first | three named tests written before the implementation they guard | pass |
| VI Honest quality | every value labelled `diagnostic, not quality`; unknown never 0 | pass |
| VII Provenance/privacy/license | spec file name + sha256 only, no paths; MIT preserved; no attribution | pass |

Re-check after design: unchanged, pass.

## Design

### Engine (mg_core, `include/midigenesis/analysis/registry_report.h`, `src/analysis/registry_report.cpp`)

- `RegistryReport registryReport(const Composition&)`: `registrySize = metricCount()`, `values = computeAllMetrics(c)`
  (registry order), `entries` pair each value with its `MetricSpec` (id, family, kind). The function is the only caller
  of `computeAllMetrics` from any host (CLI, workspace CLI, MCP).
- `Json registryReportToJson(const RegistryReport&)`: schema `mg.registry_report.v1`, `count`, `registry_size`,
  `interpretation: "diagnostic, not quality"`, `metrics: [{id, family, kind, value|null, raw|null, units, confidence,
  unknown, explanation}]`; `value` and `raw` are `null` when unknown.
- `SeedMetricStats summarizeSeedValues(const std::vector<std::optional<double>>&, const BootstrapSettings&)`: known
  values only; `mean` when known >= 1; `sd` (n-1) and percentile interval when known >= 2. Bootstrap: a fresh
  `RandomStream(settings.seed)` per metric, `resamples` draws of k indices with replacement, mean of each resample,
  `quantile7` at (1-level)/2 and 1-(1-level)/2. Non-finite values count as unknown.
- `Result<SeedVariance> seedVariance(const Realise&, int n, const BootstrapSettings&)` where
  `Realise = std::function<Result<SeedRealisation>(std::uint64_t seed)>` and `SeedRealisation{Composition score;
  std::string scoreHash;}`: seeds 1..n, `registryReport` per realisation, one `SeedMetricStats` per registered metric in
  registry order. Refuses n outside 1..100 (`analysis.seeds.n`); a realisation error is passed through unchanged; no
  partial result.
- `Json seedVarianceToJson(const SeedVariance&)`: result schema of the contract below.

### Studio command (`src/cli/studio_analyze_seeds.cpp`, mg_studio_cli)

- `addAnalyzeSeedsCommand(Registry&)` adds row `analyze seeds` (writes never, no persistent store needed, exit codes
  {0,1,2,3,4,5}); one call line in `addBuiltinCommands` (src/cli/studio_commands.cpp) and the declaration in
  `studio_core.h`.
- Catalog record (MG-684, merged from main): closed params schema (`spec`, `n` required as strings, `branch` optional),
  output schema of the result, side effect `read`, two `--json` examples on `{song}`; missing or unknown params are
  refused with `studio.usage.params` before anything opens; docs/cli/command-catalog.md regenerated.
- Handler: `params.spec` (string, required: `studio.usage.spec`), `params.n` (decimal 1..100: `studio.usage.n`), the spec
  must be an MGL plan by extension (`studio.usage.spec_format`); each seed realised with `ws::readLegacy(spec, Mgl, seed)`
  (errors: `ws.import.read` 3, `ws.import.plan` 5, `ws.envelope.*` 5), score hash = `LegacyRead::scoreHash`; result
  = `seedVarianceToJson` plus `spec: {file, sha256}`.
- Shared parser (src/cli/studio_core.cpp), two small edits: copy `--spec` and `--n` into params like `--out`; when
  neither `--project` nor `--input` is given, `--spec FILE` opens the song envelope (so revision/content_hash are
  those of the seed-1 realisation, or of `--seed`). Documented in docs/cli/studio-cli.md.

### Legacy command (`src/cli/main.cpp`)

- `cmdAnalyze --all` takes its values from `registryReport(c).values` instead of calling `computeAllMetrics` directly;
  entry shape and `metricCount` unchanged (byte-identical, checked against goldens captured before the change).

### Tests

- `core.r6_registry_report` (tests/core_standalone/r6_registry_report_check.cpp): every fixture of the metric fixture
  set plus an empty composition: count == registry size == 118 at the time of writing, ids/order equal the registry,
  family/kind equal the spec, known values identical to `computeAllMetrics`, unknown entries `null` in JSON; source scan
  of src/cli, src/cli_ws, src/mcp: no `computeAllMetrics(` / `computeExtendedMetrics(` call outside the engine, with a
  planted negative self-check; writes the count log `registry_report: count=<n> registry=<n>`.
- `core.r6_seed_variance` (tests/core_standalone/r6_seed_variance_check.cpp): 1..5 gives mean 3, SD sqrt(2.5), interval
  inside [1,5] and identical on rerun; constant values give SD 0 and [v,v]; single known value gives SD/interval null;
  all unknown gives null with known 0; NaN counted unknown; n = 0 and 101 refused; a failing realisation is passed
  through with no partial result; JSON byte-identical on rerun.
- `cli.r6_studio_analyze_seeds` (tests/cli/studio/analyze_seeds/r6_studio_analyze_seeds.cmake): `--spec pop.mgl --n 5
  --clock 2026-01-01T00:00:00Z --seed 1 --json` twice on midigenesis_ws and once on midigenesis_studio_core: identical
  bytes, equal to the golden `tests/fixtures/r6_registry_report/analyze_seeds_pop_n5.json`; negative cases `--n 0`,
  `--n 101`, `--n x`, no `--spec` (exit 2), missing file (exit 3), `.mid` spec (exit 2), invalid plan (exit 5); legacy
  `midigenesis analyze --all` on two mgproj fixtures equals the pre-feature goldens.
- Registration: tests/r6_registry_report.cmake (core tests, included from tests/CMakeLists.txt with one line) and the cli
  test in tests/cli/CMakeLists.txt.

## Files

- New: include/midigenesis/analysis/registry_report.h, src/analysis/registry_report.cpp, src/cli/studio_analyze_seeds.cpp,
  tests/core_standalone/r6_registry_report_check.cpp, tests/core_standalone/r6_seed_variance_check.cpp,
  tests/r6_registry_report.cmake, tests/cli/studio/analyze_seeds/r6_studio_analyze_seeds.cmake,
  tests/fixtures/r6_registry_report/* (goldens), docs/lab/engineering/rounds/round6/contracts/analyze-seeds.md.
- Edited (minimal): src/CMakeLists.txt (one source line if analysis sources are listed), src/cli/main.cpp (one call),
  src/cli/studio_core.h / studio_commands.cpp (one declaration, one call), src/cli/studio_core.cpp (spec/n params,
  spec as song source), tests/CMakeLists.txt (one include), tests/cli/CMakeLists.txt (one test block), .gitattributes,
  docs/cli/studio-cli.md (command row).
- Boundary (P2): analysis is mg_core (Qt-free); cli is Qt-free non-core.

## Data and fixtures

Existing engine fixtures: the metric fixture set used by the registry tests, tests/fixtures/mgl/genres/pop.mgl (seed-
dependent realisations), tests/fixtures/mgl/valid/minimal.json (no notes: every note metric unknown),
tests/fixtures/musicxml/tempo_key_changes.mgproj and tests/fixtures/r6_export/planted.mgproj (legacy goldens).

## Evidence

`.autonomy/evidence/MG-667/<utc>/`: `cli.r6_studio_analyze_seeds` golden JSON (copy + sha256), `core.r6_registry_report`
count log, named-test log, full Release ctest log, each with command, exit code, log sha256 and revision.

## Assumptions

- The generator spec is an MGL plan (`.mgl`/`.json`); `.mid`/`.mgproj` carry no seed and are refused as usage errors.
- Seeds are 1..N; N in 1..100 (100 bounds runtime; larger studies loop over specs in the runner).
- Statistics are over the normalized `value` (0..1) of each metric; `raw` is not aggregated.
- The same bootstrap seed is used for every metric so each metric's interval is reproducible on its own.
- Byte-identical whole envelopes need the R6-061 determinism options `--clock` and `--seed`; the `result` object is
  deterministic without them.
- Orchestration specialists that score candidates with `computeAllMetrics` internally are not registry-wide report paths
  (they never emit the registry) and are out of the source scan; the scan covers the user-facing hosts src/cli,
  src/cli_ws and src/mcp.

## Known issues

- LOW (analyze C3): FR-013 (no legacy alias) has no dedicated task; it holds by construction (the legacy option table
  is not edited) and the legacy goldens in `cli.r6_studio_analyze_seeds` would catch an output change.
- LOW (analyze F1/C2): wording of FR-005 and the dry-run check were fixed in the analyze remediation.

## Project Structure

### Documentation (this feature)

```text
specs/667-mg-667-registry-wide-metric-report-engine-and-seed-vari/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/analyze-seeds.md (copy of the round6 contract)
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/registry_report.h
src/analysis/registry_report.cpp
src/cli/studio_analyze_seeds.cpp
tests/core_standalone/r6_registry_report_check.cpp
tests/core_standalone/r6_seed_variance_check.cpp
tests/cli/studio/analyze_seeds/r6_studio_analyze_seeds.cmake
tests/fixtures/r6_registry_report/
```

## Complexity Tracking

No constitution violations.
