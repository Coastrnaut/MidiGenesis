# Implementation Plan: Bench three numbers (MG-1814 AC-1)

**Branch**: `feat/g-originality-perf` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

`studio bench run` (MG-719, src/cli/studio/studio_bench.cpp, Qt-free) gains an `edit_latency` block per invocation:
completion, edit (p50/p90/p95/p99) and first_playable for a fixed 128-bar, 8-track synthetic project, each with its own
statistic, budget and within flag; no combined figure. The closed report schema file gets the optional property. A new
Qt-free check (`backlog.cap_0315.ac01_edit_latency_three_numbers`) runs the smoke bench with 0 warm-ups and 2 iterations
and asserts structure only.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets) | **Primary Dependencies**: mg_core, midigenesis_studio_core (no Qt)
**Testing**: CTest, cmake -P driver over midigenesis_ws | **Target Platform**: Windows x64 (Linux/macOS dev)
**Performance Goals**: the test finishes under 60 s (smoke grid, 2 iterations) | **Constraints**: offline, Qt-free,
timings never asserted | **Scale/Scope**: one source file, one schema file, one test driver

## Constitution Check

- Qt-free core and studio core: PASS (no Qt includes; studio_bench.cpp is in the Qt-free studio core).
- Offline default: PASS (no provider, network or process launch).
- C++/CMake tooling only: PASS (cmake -P driver).
- No fabricated evidence: PASS (budgets are labelled uncalibrated targets; within_budget is a reading).
- Decision 325 (no CHART-read metric change): PASS (no metric touched).

## Project Structure

```text
src/cli/studio/studio_bench.cpp          # edit_latency block, schema text, failed_stages
resources/bench/bench-report.schema.json # optional edit_latency property
tests/cli/bench/edit_latency_check.cmake # new driver (runs the smoke bench, checks fields)
tests/cli/CMakeLists.txt                 # registers backlog.cap_0315.ac01_edit_latency_three_numbers
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # dropped-list row
```

**Structure Decision**: extend the existing bench rather than add a command (the operator already runs it).

## Complexity Tracking

None.
