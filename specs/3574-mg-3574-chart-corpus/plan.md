# Implementation Plan: MG Chart corpus manifest and the 400-song run (MG-3574)

**Branch**: `feat/mg-3570-3574-chart-parity` | **Date**: 2026-12-14 | **Spec**: [spec.md](spec.md)

## Summary

Two read-only studio commands over the private corpus. `studio chart manifest` lists one dialect's delivered song folders and the factory's reply folders and writes an MG-3572 manifest with two extra columns (`raw_from`, `build_date`). `studio chart corpus` reads one or more manifests, runs MG-3572's `paritySong` per row, adds the raw first pass (raw reply rebuilt alone, compared canonically) and writes the table and the totals per dialect and overall.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)
**Primary Dependencies**: mg_core_mgl (chart reader, expansion, parity), mg_midi (`smf_canon`), core `fs.h`/`project.h`; studio CLI registry
**Storage**: files only; manifest and table outside the repo
**Testing**: `core.chart_corpus` (temp-folder corpus built from the two fixtures), written and compiled, not run (BUILD-1000)
**Target Platform**: Windows x64 primary; Linux/macOS compile
**Project Type**: library module + CLI command
**Performance Goals**: 400 songs in one run; each song built at most twice
**Constraints**: Qt-free core; offline; no AI calls; holdout guard on every path; deterministic row order without a new sort call (rows keyed by song number in an ordered map)
**Scale/Scope**: 2 x 200 songs

## Constitution Check

- I (platforms): Windows primary; uses `std::filesystem` through `core/fs.h` UTF-8 helpers. PASS
- Qt-free core: new code in `src/mgl`, no Qt. PASS
- Offline default / no provider: no network, no AI. PASS
- Evidence and holdout: corpus outside the repo; holdout guard refuses paths. PASS
- Tooling C++/CMake, no new Python. PASS
- Shared registries: the studio command list registration (`addChartCommands`, already requested for MG-3572) covers the new commands; no root CMake change. PASS

## Project Structure

```text
include/midigenesis/mgl/chart_corpus.h   # manifest scan, corpus run, totals, table text
src/mgl/chart_corpus.cpp
src/cli/studio/studio_chart.cpp          # adds "chart manifest" and "chart corpus" rows
tests/mgl/chart_corpus_check.cpp         # core.chart_corpus
tests/mgl/CMakeLists.txt                 # registration
```

**Structure Decision**: the corpus logic lives next to `chart_parity` in mg_core_mgl so the CLI stays a thin wrapper and the test needs no studio binary.
