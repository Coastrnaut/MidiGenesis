# Implementation Plan: MG-289 Performance profiling

**Branch**: `worktree-agent-abe3da7f7b44b00c3` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free profiler `tests/tools/profile_tool.cpp` (links `mg_core`, plus `psapi` on Windows for process memory
counters). It runs each core workload in its own child process (`run`), with warm-ups and repetitions timed by a
steady clock, checks that every repetition yields the same output hash, and reports n/min/p50/p95/max/mean, notes,
throughput, peak working set and peak private bytes, and the external cost (measured zero). `baseline` writes a
never-overwritten JSON baseline with a machine/build block; `check` evaluates the ceiling tier (default gate) or the
opt-in tight tier (Release only) against it; `selftest` verifies the statistics and budget logic on synthetic
samples. A Release baseline measured on the development machine is committed as
`docs/benchmarks/perf-baseline-v1.json` and summarized in `docs/performance.md`. No production source changes.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core (`gen::composeSong`, `mgl::parseText`/`compile`, `analysis::computeMetrics`/`computeAllMetrics`, `evo::evolve`, `midi::*`, `sha256Hex`, `Json`); Windows `psapi` (`GetProcessMemoryInfo`), `__cpuid`, `GlobalMemoryStatusEx`, `RtlGetVersion`

**Storage**: `docs/benchmarks/perf-baseline-v1.json`

**Testing**: CTest `perf.selftest`, `perf.ceiling` (TIMEOUT 1800), `perf.run_unknown_workload` (exit 2), `perf.baseline_refuses_overwrite` (exit 3), `perf.tight_refused_unoptimized` (Debug configuration only, exit 2); opt-in `perf.budget_tight` (option `MIDIGENESIS_PERF_BUDGETS`, Release only, label `perf`)

**Target Platform**: Windows x64 native; Debug, Release, core-only Debug

**Project Type**: test tooling over the core library

**Performance Goals**: the default-gate ceiling check finishes in a few minutes in Debug on the development machine

**Constraints**: no flaky gate tests; no extrapolated numbers; deterministic workloads; Qt/network-free

**Scale/Scope**: 10 workloads (including `idle` start-up footprint)

## Statistic and thresholds (stated)

- Percentiles: nearest rank, p-th = sorted[ceil(p x n) - 1].
- Ceiling tier (default gate, every build type, 1 warm-up, 3 repetitions): median <= M x baseline median + 2000 ms and peak working set <= 4 x baseline peak + 512 MiB, where M = 100 for optimized builds and M = 1000 for Debug builds (Debug MSVC builds with iterator debugging run tens of times slower than Release; measured ratio recorded in the evidence).
- Tight tier (opt-in, Release only, 2 warm-ups, 15 repetitions): median <= 1.5 x baseline median + 5 ms; p95 <= 2.5 x baseline p95 + 10 ms; peak working set <= 1.5 x baseline peak + 32 MiB.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: MSVC/CMake, Windows APIs only in the test tool |
| II Offline deterministic core | Pass: no Qt/network; output hashes checked per repetition |
| III Modular engines | Pass: consumes public mg_core APIs only |
| IV MIDI correctness | Not affected |
| V Test-first | Pass: red build at `.autonomy/evidence/MG-289/red-phase-build.log` |
| VI Honest quality / performance | Pass: numbers only from stored measurements with machine block; orchestration and A6000 inference listed as not measured |
| VII Provenance | Pass: original code; no new source (feature_map rationale already recorded) |

Post-design re-check: pass.

## Project Structure

```text
tests/tools/profile_tool.cpp                 # new
tests/CMakeLists.txt                         # + appended MG-289 block (target, tests, opt-in option)
docs/benchmarks/perf-baseline-v1.json        # new: Release baseline, machine block
docs/performance.md                          # + MG-289 section (method, tiers, measured table, not measured)
docs/research/round2-musical-intelligence.md # + MG-289 note (sources)
```

## Complexity Tracking

None.
