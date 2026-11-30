# Implementation Plan: MG-141 Musical benchmark baseline

**Branch**: `main` (spec dir `141-mg-141-musical-benchmark-baseline`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free tool `tests/tools/baseline_tool.cpp` (links `mg_core` only) with two modes: `generate`
(write `docs/benchmarks/round1-baseline.json`) and `check` (regenerate restricted to the identifier
lists stored in the committed file and compare the serialized text exactly). Data: 10 presets × seeds
{2026, 7, 99} (SHA-256 of `writeSmf(compositionToSmf(c))`, bars, notes per role, 39 metric values with
unknown flags, composite + coverage via `weightProfileFor(preset)`), the reference song, and for each
of the 118 strategies in `docs/catalog/fixtures.json` the fixture fingerprint plus features (note count,
12-bin pitch-class distribution, pitch range, mean |interval|, 8-bin onset-interval distribution).
`scripts/benchmark_audit.py` (stdlib, `python -I`) turns the JSON into `docs/benchmarks/round1-audit.md`
(metric table, redundancy |r| ≥ 0.95 with ≥ 8 jointly known songs, near-duplicate strategies cosine ≥ 0.98
on both profiles within a role, known gaps) and supports `--check-stale`. CTest: `benchmark.round1_baseline`
and `benchmark.round1_audit`. No engine/metric/fixture code is touched.

## Technical Context

**Language/Version**: C++20 / MSVC 19.51 (tool); Python 3.12 stdlib (audit)

**Primary Dependencies**: mg_core only (generators, analysis, midi, core)

**Storage**: committed JSON + Markdown under `docs/benchmarks/`

**Testing**: CTest (`benchmark.round1_baseline`, `benchmark.round1_audit`), unittest for the audit statistics (`tests/scripts/test_benchmark_audit.py`)

**Target Platform**: Windows 11 x64; runs in the Qt-free core preset as well

**Project Type**: library + CLI + desktop app

**Performance Goals**: generate/check in < 30 s (31 songs incl. one 160-bar)

**Constraints**: fixed 6-decimal formatting; identical Debug/Release output; baseline IDs only

**Scale/Scope**: 31 songs, 39 metrics, 118 strategies

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| II Deterministic core | tool uses seeded deterministic engines; byte-identical regeneration | PASS |
| IV Verified MIDI | song hashes from canonical SMF bytes | PASS |
| V Test-first | audit unittest and check-mode test fail before implementation | PASS (planned) |
| VI Honest quality | audit reports measurements only; no taste claims | PASS |

Post-design re-check: PASS.

## Project Structure

```text
tests/tools/baseline_tool.cpp       # generate | check (mg_core only)
tests/CMakeLists.txt                # target + CTest entries (also in core preset)
scripts/benchmark_audit.py          # audit generator / staleness check
tests/scripts/test_benchmark_audit.py
docs/benchmarks/round1-baseline.json, docs/benchmarks/round1-audit.md
```

**Structure Decision**: tooling alongside the existing `catalog_tool`/`bench_tool`.

## Complexity Tracking

No violations.
