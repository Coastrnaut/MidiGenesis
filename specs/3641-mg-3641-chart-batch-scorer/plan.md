# Implementation Plan: MG-3641 · Batch candidate scorer with all acceptance guards in one call

**Branch**: `feat/mg-3641-batch-scorer` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3641-mg-3641-chart-batch-scorer/spec.md`

## Summary

Two thin layers over code that already exists. (1) `midigenesis suggest --score-batch FILE --out REPORT` (src/cli/suggest.cpp)
reads one batch file, verifies O and every candidate pair and, in one process, writes per pair the same `suggest` object
the single command prints (minus `elapsed_seconds`), the chart analysis with O (`chart::analyzeChart` with `original`
and `lead_lane`, which carries `chart_v2`) and the E1 delta. (2) `accept.py --batch BATCH.json` pins every sha256, runs
the decision-154 guards from review_evidence.py in-process (before scoring with `--guard-first`), calls the scorer once
for the candidates to score, and writes `mg.accept.batch/1` with guard verdicts, `refused_by` and the copied scorer parts.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang); Python 3.12 for the experiment script only (`python -I`)

**Primary Dependencies**: mg_core (chart compile/check/analysis, SMF, metrics); review_evidence.py (guards, hashing and
canonical JSON through mg_evidence review-serve)

**Storage**: files only: the batch input, the scorer report, the acceptance batch report (stdout); temporary files in a
private temporary folder removed after the run

**Testing**: CTest: `cli.chart_score_batch` (Python test, the same pattern as `cli.chart_accept`)

**Target Platform**: Windows x64 of record; Linux and macOS builds compile the C++ unchanged (no platform code added)

**Project Type**: CLI (the Qt-free `midigenesis` program) plus the experiment script

**Performance Goals**: 50 dev candidates in one scorer start; the batch is faster than 50 single scorer runs (SC-004)

**Constraints**: offline; no Qt in the scorer; no change to single-candidate outputs; std::stable_sort only; holdout
refusal for every input path; at most 4096 candidates; input caps as `suggest` (chart 262,144 bytes, MIDI 32 MiB, batch
file 8 MiB)

**Scale/Scope**: one title's candidate set per batch (tens to a few hundred candidates)

## Constitution Check

- I (native toolchains): C++ and CMake; Python only in scripts/experiments (owner exception). Pass.
- II (local-first, deterministic core): no network, no provider; the scorer is the existing Qt-free program; outputs are
  deterministic apart from the reported wall times. Pass.
- III (modular engines): no new engine; reuses `suggest` and `chart::analyzeChart`. Pass.
- IV (verified MIDI): every candidate is verified by the existing pair check (rebuilt bytes equal the supplied MIDI). Pass.
- V (proportionate verification): one targeted CTest with byte-identity comparisons and a planted refusal. Pass.
- VI (honest claims): E1 is reported only; guard verdicts are copied from the one implementation; timing is measured,
  not estimated. Pass.
- VII (provenance, privacy): dev fixtures only; no private Music data; holdout paths refused. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/3641-mg-3641-chart-batch-scorer/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/score-batch.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/cli/suggest.cpp                     # --score-batch: readScoreBatch, scoreBatchRow, suggestScoreBatch
src/cli/main.cpp                        # option table and usage line for suggest --score-batch
scripts/experiments/review/accept.py    # --batch, --guard-first; guard verdict mapping; one scorer call
scripts/experiments/review/tests/score_batch_test.py   # AC-1..AC-4 on dev fixtures
tests/cli/CMakeLists.txt                # cli.chart_score_batch
```

**Structure Decision**: extend the existing paired scorer and acceptance script; no new target, library or command family
(clarification 1).

## Complexity Tracking

| Deviation | Why needed | Simpler alternative rejected because |
|-----------|------------|--------------------------------------|
| Ledger scope names "studio chart CLI and MCP"; the batch lives in `midigenesis suggest` | AC-2 byte identity includes the scorer's own executable sha256 (`reader`) | A studio command would report another executable's sha256, so its results could never equal the single scorer's |
