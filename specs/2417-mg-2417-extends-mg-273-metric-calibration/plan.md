# Implementation Plan: Calibration distributions, a recorded screen reference set and genre-neutral ranges (MG-2417)

**Branch**: `feat/spec-ahead-5` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

- US1: in src/mcp/tools/evaluation_tools.cpp `metrics` (line 332), read `a["calibration_detail"].asBool(false)`;
  refuse it without a style (`mcp.evaluate.calibration_needs_style`); for each item, take
  `analysis::findTarget(*profile, style, v.id)` (calibration.h:70, profile from `calibration()` line 85) and write
  `calibration_distribution` {sufficient, known, total, min, q10, q25, q50, q75, q90, max, band_low, band_high,
  band_degenerate (`analysis::degenerateBand`, calibration.h:104), held_out_coverage (number or null)}. Add the input to
  `mschema` (line 768) and the optional item field to the output schema (line 780).
- US2: `ScreenOptions` (include/midigenesis/analysis/originality_screen.h:62) gains `bool recordReferenceSet = false`;
  `originalityScreenJson` (src/analysis/originality_screen.cpp) writes `reference_set` from the sources and the version
  rule already used per source (`contentVersion`, line 211-224): lines `label\tprovenance\tversion\n` sorted by label,
  `sha256:` + `sha256Hex` of their join. `studio screen` (src/cli/studio/studio_screen.cpp:121) reads
  `--record-reference-set`; the bundle option `screenRecordReferenceSet` (include/midigenesis/export/package.h:188,
  copied at src/export/package.cpp:1521).
- US3: an mg_qt_tests slot in tests/unit/test_mcp_evaluation.cpp: for every metric of `registryJson()`
  (src/analysis/metric_registry.cpp:440), `target_range` equals `findMetricSpec(id)->targetLow/High`; building every
  profile in `genreWeightProfiles()`, `presetWeightProfiles()`, `extraWeightProfiles()` (analysis.h:140-152) leaves
  `registryJson()` byte-identical; `evaluate.metrics` advisory_low/high are equal for no style and every
  `styleNames()` entry; `registryMarkdown()` (line 482) contains the genre-neutral sentence (line 489).

## Technical Context

**Language/Version**: C++20 | **Testing**: CTest; mg_qt_tests slots (test_mcp_evaluation), core standalone check
**Constraints**: mg_core (screen) Qt-free; outputs byte-identical without the new options; offline; no provider.

## Constitution Check

- Qt-free core, offline, no provider. PASS. Stored scores, metric values, bands, thresholds unchanged. PASS.
- No registry rows (decision 325). PASS. CHART: reads registry metric values only; this feature only displays existing
  calibration data and records screen inputs, so no ruling is needed. Changing calibration data, bands or ranges
  **needs a research ruling** and is not planned (FR-005).

## Project Structure

```text
src/mcp/tools/evaluation_tools.cpp
include/midigenesis/analysis/originality_screen.h, src/analysis/originality_screen.cpp
src/cli/studio/studio_screen.cpp, include/midigenesis/export/package.h, src/export/package.cpp
tests/unit/test_mcp_evaluation.cpp, tests/qt/CMakeLists.txt
tests/core_standalone/mg2417_reference_set_check.cpp (new), tests/generators/CMakeLists.txt
```

## Complexity Tracking

None. Note: MG-2304 (same branch set) also changes `ScreenOptions` and `cmdScreen`; the two are additive fields on
the same struct, merge in either order. Proposed split: MG-2417a US1 + US3 (about 2 h, MCP evaluation), MG-2417b US2
(about 1 h, screen).
