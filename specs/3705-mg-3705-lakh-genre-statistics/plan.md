# Implementation Plan: Per-genre and all-genre metric statistics from the Lakh scores

**Branch**: `feat/mg-3705-lakh-genre-statistics` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3705-mg-3705-lakh-genre-statistics/spec.md`; rules file `research-lakh.md`
sha256 `4478ee85f546857cac1aff453ad07ec7f602c4f42c8c50c44d925c0f412d1c91` (sections 1, 2, 7, 8).

## Summary

A new `mg_evidence lakh-stats` command joins MG-3704's corpus.tsv (the kept files with their artist key and fold, after
MG-3704's `lakh-select` applied the frozen corpus rules) and selection.json with the stage 1 score table (MG-3703
format), the tagtraum CD2C and CD2 labels and (optionally) the stage 2 table and a Last.fm tag export, all read from
MidiGenesis-tmp. It never recomputes a corpus rule, an artist key or a fold. It assigns T1/T2/T3 labels, decides each
genre's status and tier set, and writes one canonical JSON file of aggregate statistics:
`resources/analysis/statistics/lakh-genre-statistics-v1.json`. Quantiles reuse the core's `quantile7`; the cluster
bootstrap reuses the core's seeded random stream and cluster draw. The tests build synthetic inputs in code; nothing in
the build, tests or gates reads the dataset.

Implementation waits for MG-3704 (the score table). Everything up to tasks is done now (schedule rule 2, pipelined Spec
Kit); the input contract [contracts/lakh-score-table.md](contracts/lakh-score-table.md) is the hand-off to MG-3704.

## Technical Context

**Language/Version**: C++20 (MSVC and the repo presets; portable standard C++ for Linux and macOS CI). No Python.

**Primary Dependencies**: mg_core only (`mg::Json`, sha256 in `core/hash.h`, `analysis/experiment_stats.h`:
`quantile7`, `RandomStream`, `drawClusterUnits`, `limits`). mg_evidence_lib's `canonjson` writer. No Qt, no network, no
SQLite.

**Storage**: input files outside the repo (paths as arguments); one committed output JSON (about 2-4 MB estimated:
about 130 metrics x about 25 quantile populations x 15 numbers, plus fold rows for about 5 profile genres).

**Testing**: CTest programs in `tests/evidence/lakh_stats/`, registered as `evidence.lakh_stats_rules`,
`evidence.lakh_stats_determinism`, `evidence.lakh_stats_no_per_song` and `evidence.lakh_stats_refusals`. Each
generates its synthetic inputs into the test's binary folder at run time (made-up ids such as `TRSYN0000000001`, made-up
artist names, made-up metric values); no fixture file holds Lakh-derived data.

**Target Platform**: Windows x64 for the run of record; the code is portable and builds in Linux and macOS CI.

**Project Type**: CLI command in the evidence tool (Qt-free, never installed).

**Performance Goals**: the real run finishes within 30 minutes on the dev machine at below-normal priority (estimated
cost dominated by the all-genre bootstrap: 2,000 resamples x about 130 metrics x up to about 18,000 values, and file-level resamples of up to about 178,000 values
for the optional `all_lakh_full` block, five quantiles from
one partial sort per resample). The synthetic tests each finish within 60 s.

**Constraints**: byte-identical output (FR-023); no per-song data (FR-022); no metric value change (FR-004); rules file
hash pinned (FR-002); the core stays Qt-free; the tool refuses before writing anything.

**Scale/Scope**: about 18,000 corpus rows before validity filters per research's planning counts (fewer after them),
plus an optional stage 2 table of about 160,000 rows; 15 CD2C genres; 2 Last.fm sets.

## Constitution Check

- I (Native toolchains): C++20 and CMake in the existing evidence tool; no new language, no Python. Pass.
- II (Offline, deterministic core): no network or download; seeded bootstrap; canonical output; the core gains no
  dependency. Pass.
- III (Modular, safe integrations): the dataset is optional, outside the repo, read only by a hand-run command; the
  licences of S1261-S1264 are recorded in the output; S1264's licence (research only, strictly non-commercial, verified by research 2026-12-18) keeps the Last.fm block research-only.
  Pass.
- IV (MIDI correctness): no MIDI parsing here (MG-3704 does it). Pass.
- V (Proportionate verification): the four feature tests plus the evidence area tests; product guards because CMake
  changes. Pass.
- VI (Honest claims): the file states it describes human transcriptions, not quality; observed vs expected tiers are
  reported, not adjusted. Pass.
- VII (Provenance, privacy, licence): attribution block; no per-song data; tagtraum labels never ship as labels (only
  counts and statistics). Pass.

Re-check after design: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/3705-mg-3705-lakh-genre-statistics/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   ├── lakh-stats-command.md
│   ├── lakh-score-table.md
│   └── lakh-genre-statistics-file.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/evidence/
├── lakh_stats.h              # data types and pure functions (parsers, corpus rules, tiers, folds, statistics, writer)
├── lakh_stats.cpp
├── lakh_stats_commands.cpp   # argument parsing, refusals, file reading and the atomic write
├── commands.h / main.cpp     # registration of `lakh-stats` (one line each)
└── CMakeLists.txt            # the two new sources
tests/evidence/
├── lakh_stats/
│   ├── lakh_stats_test.cpp   # synthetic input generator and the four test modes
│   └── CMakeLists.txt
└── CMakeLists.txt            # add_subdirectory(lakh_stats)
resources/analysis/statistics/
└── lakh-genre-statistics-v1.json   # written by the real run, committed once
```

**Structure Decision**: the evidence tool already holds the Qt-free experiment and evidence commands and links mg_core's
statistics; a new studio command would pull this research-only aggregation into the product CLI. The output goes under
`resources/analysis/` beside the CHART profiles that MG-3706 will build, and outside `docs/`, so the tracked docs count
is unchanged.

## Complexity Tracking

No constitution violation. One custom loop: the bootstrap computes all five quantiles from one resample (instead of five
calls of `clusterBootstrapCi`), using the same core random stream and cluster draw; see research.md R3.
