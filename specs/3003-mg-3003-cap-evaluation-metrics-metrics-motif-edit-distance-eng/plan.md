# Implementation Plan: MG-3003 An intro figure is no longer taken for the theme

**Branch**: `feat/spec-ahead-5` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A motif reference report in mg_core: it cuts the development metrics' melody line into the same four-interval cells, says where the metrics' reference cell (cell 0) starts and whether it is inside a leading intro section, and, when it is, cuts the line again from the first note after the intro and reports the theme there with the mean edit distance and exact repeats of the later cells. `midigenesis analyze` prints it as `motifReference` outside `--all`. The development metrics, the registry and everything the CHART reads are untouched; the change of the metric itself is left for a research or owner ruling.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core (analysis, core); no Qt
**Storage**: none
**Testing**: CTest core standalone program in `tests/analysis/`; the existing `core.metrics_identity_w1` proves every metric value is unchanged
**Target Platform**: Windows x64 of record; Linux and macOS development
**Project Type**: Qt-free core library plus CLI
**Performance Goals**: linear in the melody line plus O(cells x 16) edit distances
**Constraints**: offline, deterministic, no metric/registry/statistics change, `analyze --all` byte-identical
**Scale/Scope**: 1 header, 1 source, CLI edit, 1 test file, CMake registration

## Constitution Check

- I toolchains: plain C++20. PASS
- II offline deterministic core: reads the song only. PASS
- III modular, Qt-free: new analysis module. PASS
- IV MIDI correctness: bars from `TimeMap::tickToBar`, section ends from `TimeMap::barToTick(startBar + bars)`. PASS
- V proportionate verification: planted songs with known answers, 2 planted wrong reports, metric identity test. PASS
- VI honest claims: the report states it is not a metric and that the metric still uses cell 0; the intro rule is a convention. PASS
- VII provenance: made-up test melodies only. PASS

Post-design: PASS.

## Project Structure

### Documentation

```text
specs/3003-mg-3003-cap-evaluation-metrics-metrics-motif-edit-distance-eng/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/motif-reference.md
└── tasks.md
```

### Source Code

```text
include/midigenesis/analysis/motif_reference.h   NEW  MotifReference struct, motifReference(), motifReferenceToJson()
src/analysis/motif_reference.cpp                 NEW  (globbed by src/CMakeLists.txt, no CMake edit)
src/cli/main.cpp                                 EDIT cmdAnalyze (line 956): `if (!all) out["motifReference"] = ...` beside `playing`
tests/analysis/motif_reference_check.cpp         NEW
tests/analysis/CMakeLists.txt                    EDIT register program and entries
tests/r6/end_user_paths/honesty-reasons.json     EDIT one reviewed entry
```

Code read for this plan:
- `src/analysis/metric_development.cpp:22-37` `lineOf`: intervals and inter-onset intervals of `detail::melodyLineOf(c)`; `:38-49` `levenshtein` (unit costs); `:50` `sub(v, from)` takes 4 values; `:133-147`: M = `sub(l.iv, 0)`, later cells `sub(l.iv, 4*j)` for j = 1..m, mean distance. All in an anonymous namespace; the new module repeats `levenshtein` (12 lines) so the metric file is not edited at all.
- `src/analysis/metric_interval.cpp:83`: `detail::melodyLineOf(c)` is `melodyNotes(c)`, public in `include/midigenesis/analysis/analysis.h:74`; `melodySource(c)` (line 73) gives the tracks of that line. The new module uses both public functions.
- `include/midigenesis/core/score.h:76-84` `Section{label, type, startBar, bars, ...}`: `type` holds "intro"; label may say "intro".
- `src/cli/main.cpp:956-1035` cmdAnalyze: the `playing` part is guarded by `!all`; the new part uses the same guard.
- `tests/analysis/CMakeLists.txt:214-226` `core.metrics_identity_w1`: every registered metric value is compared with a recorded table, so an accidental change to the development metrics fails it.
- Note on the CHART: `resources/analysis/range/declaration-v1.json` and `resources/analysis/statistics/genre-statistics.json` hold `development.motif_edit_distance`; this plan touches neither.

**Structure Decision**: same shape as the MG-3056 playing report. Shares `src/cli/main.cpp` cmdAnalyze and `tests/analysis/CMakeLists.txt` with MG-3000 (additive lines next to each other; merge note).

## Complexity Tracking

None. Needs research or owner ruling (not planned): a `@2` development metric that skips the intro.
