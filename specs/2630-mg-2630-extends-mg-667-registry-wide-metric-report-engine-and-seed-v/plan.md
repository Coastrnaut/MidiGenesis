# Implementation Plan: Seed-aware comparison reports and per-leap response report (MG-2630)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

MG-667's engine (include/midigenesis/analysis/registry_report.h, src/analysis/registry_report.cpp) already realises one
MGL plan with seeds 1..N and summarises every registered metric (`summarizeSeedValues`: known/unknown, mean, sample SD,
percentile bootstrap of the mean with `RandomStream(settings.seed)` and `stats::quantile7`). This feature adds a
two-sided `seedComparison()` beside `seedVariance()` (same realisation callback per side, plus a bootstrap of the
difference of means), exposes it as a new row `studio analyze seeds-compare --spec A --against B --n N` in
src/cli/studio/studio_analyze_seeds.cpp (the MG-667 row, its handler and schemas are untouched; the new row reuses its
`seedCount` parsing), and gives the three single-sample comparison reports a sample statement: the durable-critique
role tool `evaluate_compare` (src/orchestration/durable_critique.cpp:546) gets the same `sample` object, the MCP `evaluate.compare` result (src/mcp/tools/evaluation_tools.cpp
`compare()`, line ~544, and its output schema at line ~854) gets a `sample` member, and the MG-502 comparison
(include/midigenesis/orchestration/compare_metrics.h) gets a free function `comparisonSample(const MetricComparison&)`
kept outside `toJson()` and the fingerprint, as MG-1385 did for section values.

For AC-2 a new Qt-free `leapResponses(const Composition&)` (new header include/midigenesis/analysis/leap_response.h,
source src/analysis/leap_response.cpp) walks `melodyNotes(c)` (the line both `melody.leap_recovery` in
src/analysis/analysis.cpp:354-374 and `interval.gap_fill` in src/analysis/metric_interval.cpp:152/166 read) and judges
every leap (|iv| >= 5) under both rules exactly as those metrics do, with each answer's step. A new read-only studio
command `studio analyze leaps` (new file src/cli/studio/studio_analyze_leaps.cpp, collected by studio_sources.cmake)
prints it. The test checks the per-rule shares against `registryReport()` values, so a rule drift between the report
and the metric fails.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core analysis (`registry_report.h`, `metric_registry.h`, `analysis.h` `melodyNotes`,
`core/time.h` `TimeMap::positionAt`, `stats::quantile7`, `RandomStream`); studio CLI (`studio_core.h` Registry,
CommandRow, CatalogInfo); MCP evaluation tools; orchestration compare_metrics (mg_core)
**Storage**: none (read-only; nothing written)
**Testing**: new programs `seed_comparison_check` (`backlog.r8_357.ac01`) and `leap_response_check`
(`backlog.r8_357.ac02`) in tests/core_standalone/, registered in tests/registry_report.cmake; CLI tests
`cli.r8_357_analyze_seeds_compare` and `cli.r8_357_analyze_leaps` (cmake -P scripts under
tests/cli/studio/analyze_seeds/ and tests/cli/studio/analyze_leaps/, registered in tests/cli/CMakeLists.txt next to
`cli.r6_studio_analyze_seeds`); MCP, role-tool and MG-502 sample statements asserted in `seed_comparison_check` through the evaluation tool
registry on a planted project; existing `core.r6_registry_report`, `core.r6_seed_variance`, `cli.r6_studio_analyze_seeds`
unchanged and passing
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core, CLI and MCP
**Performance Goals**: `seeds-compare --n 5` finishes in about twice the time of `--n 5` (two realisation sets); the
difference bootstrap adds 10,000 resamples per metric, the same order as MG-667
**Constraints**: mg_core stays Qt-free and network-free; no provider; nothing written; no personal path in output (file
name and sha256 only); unknown never 0; MG-667 goldens byte-identical
**Scale/Scope**: about 150 lines in registry_report.cpp, 150 in leap_response.cpp, two CLI rows, one MCP field, one
accessor, two test programs, two CLI scripts

## Constitution Check

- I/II Qt-free, offline core: all new logic in mg_core analysis/orchestration; no network, no Qt. PASS
- III Safe optional integrations: no provider, mocks irrelevant, nothing sent or resent. PASS
- V Proportionate verification: two focused programs, two CLI scripts, MG-667 tests as regression. PASS
- VII Privacy: outputs carry metric ids, numbers, file name and sha256 only. PASS
- Metrics are diagnostics: every new result carries `diagnostic, not quality`; no ranking added. PASS
- Golden rule: MG-667 goldens and the MG-502 fingerprint untouched; new goldens are new files. PASS

Post-design re-check: PASS (no new dependency, no Qt in core, no golden rewritten; the MCP output schema gains an
optional-in-old-readers member, which changes the tool census only if the census hashes the output schema; see R6).

## Project Structure

### Documentation (this feature)

```text
specs/2630-mg-2630-extends-mg-667-registry-wide-metric-report-engine-and-seed-v/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/seed-compare-and-leaps.md
└── checklists/requirements.md, checklists/comparison-reports.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/registry_report.h   # SeedComparison, SeedComparisonRow, ComparisonSample, seedComparison(),
                                                 # seedComparisonToJson(), comparisonSampleToJson()
src/analysis/registry_report.cpp                 # seedComparison: two seedVariance-style passes + difference bootstrap
include/midigenesis/analysis/leap_response.h     # LeapResponse, LeapRuleSummary, LeapReport, leapResponses(), leapReportToJson()
src/analysis/leap_response.cpp                   # per-leap judgement under melody.leap_recovery and interval.gap_fill
src/analysis/CMakeLists or the mg_core source list  # add leap_response.cpp
src/cli/studio/studio_analyze_seeds.cpp          # new row analyze seeds-compare (own catalog); analyze seeds untouched
src/orchestration/durable_critique.cpp           # evaluate_compare role tool: sample object
src/cli/studio/studio_analyze_leaps.cpp          # new row "analyze leaps"; addAnalyzeLeapsCommand in studio_commands.cpp
src/cli/studio/studio_core.h, studio_commands.cpp  # declaration and registration
src/mcp/tools/evaluation_tools.cpp               # evaluate.compare: r["sample"] + output schema member
include/midigenesis/orchestration/compare_metrics.h, src/orchestration/compare_metrics.cpp  # comparisonSample()
tests/core_standalone/seed_comparison_check.cpp  # backlog.r8_357.ac01
tests/core_standalone/leap_response_check.cpp    # backlog.r8_357.ac02
tests/registry_report.cmake                      # registers both
tests/cli/studio/analyze_seeds/r8_357_analyze_seeds_compare.cmake, tests/cli/studio/analyze_leaps/r8_357_analyze_leaps.cmake
tests/cli/CMakeLists.txt                         # cli.r8_357_analyze_seeds_compare, cli.r8_357_analyze_leaps
tests/fixtures/r6_registry_report/analyze_seeds_compare_pop_n3.json, analyze_leaps_planted.json   # new goldens
tests/resources/generated/reference/interfaces/interface-index.json   # regenerated (new CLI row, new schema literals)
tests/governance/gate_core_step/core-step-dropped-tests.tsv            # rows for the new cli.* tests if dropped
docs/cli/studio-cli.md                           # document both commands
```

**Structure Decision**: extend the MG-667 engine file for the comparison (one implementation of the statistics) and add
one small analysis unit for leaps; no new library.

## Splits

- GUI split: show the MG-502 sample statement in the compare metrics panel (src/gui/compare_metrics_panel.cpp) and the
  per-leap list in the studio (studio window slot); needs a new id.

## Complexity Tracking

None.

## Results

Results: backlog.r8_357.ac01 (no. 6150), ac02 (6151) and the two CLI tests (4145, 4146) passed in gate 32 (cd0451833d). (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, sha256 fd8a6bc80f, read at cd0451833d; log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log; boxes left open for a re-read)
