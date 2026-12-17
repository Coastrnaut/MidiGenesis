# Implementation Plan: MG-3621 · F14 Differential test harness

**Branch**: `speckit/f-catalogue-b` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

scripts/experiments/review/tests/differential_test.py (ctest core.differential_harness) mutates the two archival
charts with a seeded generator, runs each case through the native check (tests/mgl/diff_native_check.cpp, in
mg_core_tests), `midigenesis_studio_core studio chart check --json`, and `midigenesis_mcp` chart.check as modern and
legacy stdio clients, minimizes and records disagreements, replays committed records, and drives `midigenesis
midi-export`, the queue store (queue_store.py), the measurement memory (review_evidence.py MeasurementCache repair),
manifest quarantine (experiment.py `quarantine`/`proven` in `reprove`), the 058 ceiling (`conditional_limit`) and
old clients. Built and gated in 20261217T051341Z. Remaining from the clarifications: a record round trip in every run.

## Technical Context

**Language/Version**: Python 3 (experiment pipeline exception, `python -I -B`), C++20 native leg
**Primary Dependencies**: mg_core (chart check), the CLI, studio core host and MCP server executables (all Qt-free)
**Storage**: temporary folder under the test's build output; committed records under tests/fixtures/differential/failures (none yet)
**Testing**: CTest core.differential_harness (900 s, Windows with MG_EXPERIMENT_PYTHON)
**Target Platform**: Windows x64 of record (the test is registered only on WIN32)
**Project Type**: test harness
**Performance Goals**: under 900 s
**Constraints**: offline, no provider, REAPER, network or private data; seeded; non-musical mutations only
**Scale/Scope**: 50 chart cases x 4 legs, 21 fault positions, 3 cancellations, 4 memory forms, 6 export kills

## Constitution Check

| Principle | Verdict |
|---|---|
| I Native toolchains | Pass: Python only inside scripts/experiments (named exception); the native leg is C++. |
| II Offline, deterministic core | Pass: seeded, offline, temporary stores; core unchanged by the harness. |
| III Modular engines | Pass: exercises public entry points only. |
| IV Verified MIDI correctness | Pass: repeated exports byte-identical; partial MIDI never left. |
| V Proportionate verification | Pass: one harness test; minimized records instead of large corpora. |
| VI Honest quality | Pass: old failures reported as reproducing or not; nothing is silently dropped. |
| VII Provenance and privacy | Pass: committed fixtures only; failure records embed only fixture-derived bytes. |

Post-design re-check: unchanged.

## Project Structure

```text
scripts/experiments/review/tests/differential_test.py   harness (cases, legs, minimize, record, replay, export, store, memory, manifest, ceiling, old clients)
scripts/experiments/review/review_evidence.py           MeasurementCache: damaged entries replaced atomically (repaired count)
scripts/experiments/review/experiment.py                quarantine(), proven(): manifest and pair drift refused and recorded
scripts/experiments/review/queue_store.py               title store (location, publish, recover) under test
tests/mgl/diff_native_check.cpp                         native leg (checkJson of checkChart per file)
tests/mgl/CMakeLists.txt                                diff_native_check program and core.differential_harness
tests/fixtures/chart/funk-002.mgchart, industrial-035.mgchart
```

## Complexity Tracking

None.
