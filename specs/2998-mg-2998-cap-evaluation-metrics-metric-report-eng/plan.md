# Implementation Plan: MG-2998 Metric coverage report

**Branch**: `feat/spec-ahead-10` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2998-mg-2998-cap-evaluation-metrics-metric-report-eng/spec.md`

## Summary

A pure function builds the coverage report from the rows `metrics batch` already scored (its `BatchRow::statuses`,
"known" | the unknown explanation | "not scored", and `BatchRow::ok()`), plus each metric's `MetricSpec::unknownWhen`.
`studio metrics batch` gains an opt-in `--coverage FILE`. The table text and the summary without the flag are unchanged.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core `analysis` (`include/midigenesis/analysis/metrics_batch.h`, `src/analysis/metrics_batch.cpp`, `metric_registry.h` `MetricSpec::unknownWhen` line 101), `src/cli/studio/studio_metrics_batch.cpp` | **Storage**: one tab-separated file

**Testing**: CTest; `tests/cli/studio/metrics_batch/metrics_batch_check.cpp` gains modes `coverage-units` and `coverage-planted`; `tests/cli/studio/metrics_batch/metrics_batch_cli.cmake` gains case B10 (`--coverage` end to end, refusal of an existing file, byte identity without it)

**Target Platform**: Windows x64 of record; Linux and macOS | **Project Type**: Qt-free core + studio CLI

**Performance Goals**: one pass over rows x metrics (no re-scoring): under 5% of the batch time on 100 songs

**Constraints**: table and summary byte-identical without `--coverage`; no value, registry row, CHART input or stored song changes; Qt-free; offline

**Scale/Scope**: about 2.5 h; no split needed

## Constitution Check

II PASS (deterministic, counts derived from the table's rows); V PASS (planted mode); VI PASS (counts and recorded conditions only); offline PASS. Post-design PASS.

## Files (opened and checked)

| File | Change |
|------|--------|
| `include/midigenesis/analysis/metrics_batch.h` | `inline constexpr const char* kMetricsBatchCoverageSchema = "mg.metrics_batch.coverage/1";` `struct CoverageLine {std::string metric; std::uint64_t eligible = 0, missing = 0, notScored = 0; std::string failureCondition, topReason; std::uint64_t topReasonCount = 0;};` `std::vector<CoverageLine> metricsBatchCoverage(const std::vector<const BatchRow*>& rows);` `std::string metricsBatchCoverageText(const std::vector<CoverageLine>&, const std::string& scorerSha256, std::uint64_t rows, std::string_view unit);` `Result<void> validateCoverage(const std::vector<CoverageLine>&, const std::vector<const BatchRow*>& rows);` |
| `src/analysis/metrics_batch.cpp` | per registry metric i: failed row -> notScored; ok row with `statuses[i] == "known"` -> eligible; else missing and the reason counted; top reason = highest count, ties by the smaller text; failureCondition = `metricRegistry()[i].unknownWhen` verbatim; text: `# mg.metrics_batch.coverage/1`, `# scorer_sha256 <sha>`, `# rows <n> <songs|windows>`, header `metric\teligible\tmissing\tnot_scored\tfailure_condition\ttop_reason\ttop_reason_count`, cells through the existing `cell()` (tabs and line ends become spaces); validator: line per metric in registry order, eligible + missing + not_scored = rows, counts equal to a recount, failure condition non-empty and equal to the registry |
| `src/cli/studio/studio_metrics_batch.cpp` | value option `coverage`; an existing file without `--overwrite` refused before scoring (`studio.output.exists`, as for `--out` at line 94); after the table is written, build the rows view (part mode: every `PartRow::row`), write through `inv.writeOutput(..., "tsv")`; add `coverage` and `coverage_schema` to the summary only then; catalog `params.coverage` and the two optional output fields |
| `tests/cli/studio/metrics_batch/metrics_batch_check.cpp` | modes `coverage-units` (five synthetic rows: 3 known, 1 unknown, 1 failed) and `coverage-planted` |
| `tests/core/CMakeLists.txt` (after line 1779) | `backlog.mg_2998.ac01_eligible_missing_condition` (coverage-units) and `backlog.mg_2998.ac01_planted` (coverage-planted) |
| `tests/cli/studio/metrics_batch/metrics_batch_cli.cmake` | case B10 inside `cli.metrics_batch` |
| `tests/resources/generated/reference/cli/command-catalog.md`, `cli-reference.md`, `parity-report.md`, `tests/cli/studio/parity/parity-map.json`, interface index | regenerated for the new option |

## Tests and planted faults

- `backlog.mg_2998.ac01_eligible_missing_condition`: on the five rows, harmony.chord_tone_duration gives 3/1/1 with its condition and reason x1; every metric sums to 5; a metric known everywhere has missing 0 and an empty top reason. Covers all four asks (CX015-0220, CX015-0392, CX016-0280, CX017-0021).
- `backlog.mg_2998.ac01_planted`: four mutated reports (one sum off by one; eligible and missing swapped against the rows; a blank failure condition; a dropped line) are each rejected by `validateCoverage` (PASS `metrics_batch_check: OK coverage-planted [(]4 rejected[)]`).
- Regression: `^(cli\.metrics_batch|core\.metrics_batch_units|core\.r6_studio_catalog_|governance\.interface_index)`.

## Complexity Tracking

None.

## Change of 2026-12-31

Where this differs from the text above, this holds: the report is written before the table (59eda7c72e); `metricsBatchCoverageText` also
takes the table's text and writes `# table_sha256 <hex>`; reasons are tallied with their numbers taken out and shown as the smallest text
of the group; new cases `coverage-time` in metrics_batch_check.cpp and B11 and B12 in metrics_batch_cli.cmake.
