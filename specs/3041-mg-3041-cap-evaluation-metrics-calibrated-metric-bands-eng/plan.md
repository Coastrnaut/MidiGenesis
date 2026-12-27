# Implementation Plan: MG-3041 Every metric shown for each role of a song

**Branch**: `feat/spec-ahead-5` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Two Qt-free core helpers and one CLI option. `roleOnlySongs(c)` splits a song into one role-only song per role present (parts of that role plus every song-level element). `listedMetricValues(c)` returns the metric entries exactly as `analyze --all` lists them today (registry values from `registryReport`, then the baseline entries of `computeMetricsLegacyV1` laid over them, MG-3527), so a per-role value equals what `analyze --all` lists for a file holding only that role. `cmdAnalyze` uses `listedMetricValues` for its `--all` map (a refactor guarded by the existing goldens) and, with `--by-role`, adds `byRole`.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core analysis (registry_report.h, analysis.h `computeMetricsLegacyV1`), core score model
**Storage**: none; read-only
**Testing**: core program `tests/analysis/role_metrics_check.cpp`; CLI script `tests/cli/analyze_by_role.cmake`; existing goldens `cli.r6_studio_analyze_seeds` (legacy `analyze --all` against captured goldens), `cli.analyze_all_metrics`, `core.r6_registry_report`
**Target Platform**: Windows x64 of record; Linux and macOS development
**Project Type**: Qt-free core plus CLI
**Performance Goals**: one registry pass per role present (at most 13), opt-in
**Constraints**: without `--by-role` the output is byte-identical; nothing written; no metric or registry row changes
**Scale/Scope**: 1 header, 1 source, main.cpp hunks, README paragraph, 2 tests

## Constitution Check

- I toolchains: C++20, CMake. PASS
- II offline, deterministic: pure reading, fixed role order. PASS
- III Qt-free core: new helpers in mg_core. PASS
- IV MIDI correctness: role-only songs keep the time map, so ticks and bars stay as in the song. PASS
- V proportionate verification: planted 3-role song, 3 planted wrong reports, existing goldens for the refactor. PASS
- VI honest claims: values are the same metrics on smaller songs, named as such; per-role bands are a ruling item, not claimed. PASS
- VII provenance: made-up fixture. PASS

Post-design: PASS.

## Project Structure

### Documentation

```text
specs/3041-mg-3041-cap-evaluation-metrics-calibrated-metric-bands-eng/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/by-role.md
└── tasks.md
```

### Source Code

```text
include/midigenesis/analysis/role_metrics.h   NEW  RoleSong{role, parts, notes, Composition song}; roleOnlySongs(c);
                                                    ListedMetric{id, value, unknown, confidence, explanation};
                                                    listedMetricValues(c) (registry order, --all assembly);
                                                    roleMetricsJson(c) (the byRole array, --all entry shape)
src/analysis/role_metrics.cpp                 NEW  (globbed by src/CMakeLists.txt:19-22; re-run cmake --preset)
src/cli/main.cpp                              EDIT option table line 155: add "by-role" to analyze's flags;
                                                    usage line 234: name --by-role; cmdAnalyze lines ~1008-1012: the --all
                                                    map from listedMetricValues (same values, same order); new byRole part
docs/cli/README.md                            EDIT one paragraph on --by-role near the analyze options (line ~471)
tests/analysis/role_metrics_check.cpp         NEW  cases split, equal, planted
tests/analysis/CMakeLists.txt                 EDIT register (pattern lines 3-10)
tests/cli/analyze_by_role.cmake               NEW  shape of byRole; output without --by-role unchanged
tests/cli/CMakeLists.txt                      EDIT register cli.analyze_by_role
tests/r6/end_user_paths/honesty-reasons.json  EDIT reviewed entry
```

Code read for this plan:
- `include/midigenesis/analysis/registry_report.h:24-41`: `registryReport(c)` = exactly `computeAllMetrics(c)` in registry order; hosts must take registry values from it (core.r6_registry_report scans src/cli).
- `src/cli/main.cpp:983-1012`: `computeMetricsLegacyV1` for the baseline; under `--all` the map is filled from `registryReport(c).values`, then the baseline entries overwrite (all of them when no `--melody-track`); entry = {value, unknown, confidence, explanation}.
- `src/cli/main.cpp:155,234`: analyze option table and usage line.
- `include/midigenesis/core/score.h:43-46,122-146`: `TrackRole` order (Drums .. Other), `roleName`, `Composition` fields (timeMap, key, keyDeclared, tempoDeclared, keyChanges, sections, chords, motifs, tracks, seed, metadata).
- `tests/cli/CMakeLists.txt:1049-1058`: `cli.r6_studio_analyze_seeds` compares legacy `analyze --all` with goldens.

**Structure Decision**: the `--all` assembly moves into core so the per-role view and `--all` cannot disagree.

## Complexity Tracking

None.
