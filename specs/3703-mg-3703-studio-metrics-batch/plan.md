# Implementation Plan: All-metrics batch table (`studio metrics batch`)

**Branch**: `feat/mg-3703-metrics-batch` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3703-mg-3703-studio-metrics-batch/spec.md`

## Summary

One studio command scores a list of song files with every registered metric in one process and writes one TSV table
(row per file, value and status column per metric, file sha256, scorer sha256). The table logic sits in a new Qt-free
core unit (`analysis/metrics_batch`), which reuses the exact `analyze --all` path: the shared song loader (moved out of
`src/cli/main.cpp` into core so both hosts load identically), `analysis::registryReport` for every metric, and the
`--melody-track` replacement rule for mapped rows. Numbers are written with the core JSON number writer, the same one
`analyze` prints with. Rows are computed on 1..16 threads into a vector indexed by list position, so the text is the
same for every `--jobs`.

## Technical Context

**Language/Version**: C++20 (MSVC Release, Ninja presets); CMake 3.25+

**Primary Dependencies**: mg_core only (analysis, midi, theory, composer, export, core); studio host `mg_studio_cli`

**Storage**: input files read; one output TSV written through a temporary file and a rename

**Testing**: one Qt-free check program in `mg_core_tests` (`metrics_batch_check`) plus a `cmake -P` CLI test driving
`midigenesis analyze --all` and `midigenesis_studio_core studio metrics batch` on committed fixtures

**Target Platform**: Windows x64 of record; Linux/macOS dev builds (no platform-specific code)

**Project Type**: CLI command over a core library

**Performance Goals**: no process per file; 100 files timed at `--jobs 1` and `--jobs 4` against the `analyze` loop

**Constraints**: byte-identical output for any rerun and any `--jobs`; values identical to `analyze --all`; no metric
code changes; offline

**Scale/Scope**: about 6,000 files x 133 metrics (about 1.6 M cells, a few tens of MB of text, held in memory once)

## Constitution Check

- I Native toolchains: MSVC/CMake only; no new tools. PASS
- II Local-first, offline, deterministic core: no network; logic in mg_core (no Qt); output deterministic by
  construction (list order, registry order, fixed number writer, `\n`). PASS
- III Modular engines: new core unit; studio host only parses options, reads and writes files. PASS
- IV Verified MIDI correctness: the MIDI reader is the existing one, unchanged. PASS
- V Proportionate verification: targeted check program + CLI equivalence test on fixtures; product guards since tests/
  and CMake change. PASS
- VI Honest quality claims: the summary and the docs say "diagnostic values, not quality judgements". PASS
- VII Provenance and privacy: the table holds list entries as written (no resolved absolute path), sha256 and the scorer
  digest; no private data is committed (fixtures are repository files). PASS

Re-check after design: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3703-mg-3703-studio-metrics-batch/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/cli.md
├── checklists/
└── evidence/timing.md      (100-file timing, written at implement)
```

### Source Code (repository root)

```text
include/midigenesis/analysis/metrics_batch.h   new: list/map parsing, row scoring, table text, scorer digest, song loader
src/analysis/metrics_batch.cpp                 new (globbed into mg_core_analysis)
src/cli/main.cpp                               loadAny() calls analysis::openSongForAnalysis (same behaviour)
src/cli/studio/studio_metrics_batch.cpp        new: the `metrics batch` row, catalog and handler
src/cli/studio/studio_core.h/.cpp              CommandRow::valueOptions (an option that is a global flag elsewhere takes a
                                               value for this command: --list); option mapping for the row
src/cli/studio/studio_commands.cpp             register the row
src/CMakeLists.txt                             add studio_metrics_batch.cpp to MG_STUDIO_CLI_SOURCES if listed by name
tests/cli/studio/metrics_batch/                new: metrics_batch_check.cpp, metrics_batch_cli.cmake
tests/cli/CMakeLists.txt                       register both tests
generated: cli-reference.md, command-catalog.md, parity-map.json, parity-report.md, studio-action-audit, interface-index
```

**Structure Decision**: one core unit plus one studio command file, as in the sibling `metrics card` command.

## Complexity Tracking

None. The `valueOptions` row field is the smallest way to let `--list` take a value for this command while it stays a
flag for `mgl diagnostics --list`.
