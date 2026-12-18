# Implementation Plan: Interleaved, order-seeded factory runs (MG-3690)

**Branch**: `feat/mg-3690-factory-interleaved-order` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3690-mg-3690-factory-interleaved-order/spec.md`

## Summary

`factory interleave` sends the cells of 2..16 factory run folders in one seeded order. The interleave plan
(`mg.factory.interleave/1`) names the runs and the seed. The order (`mg.factory.order/1`) is one SplitMix64
Fisher-Yates permutation of every (run, cell) pair, taken from the plan's canonical order. Every run folder's `run.json`
gets an `interleave` pin, which its consent covers. The runner sends one position at a time, through the existing
MG-3656 runner, restricted to that one cell's first attempt. Records get an order stamp, and envelopes get the seed and
the order hash.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake presets

**Primary Dependencies**: mg_core only (core/json, sha256, platform file helpers); no Qt, no network

**Storage**: files in the run folders and the interleave output folder (JSON, TSV)

**Testing**: CTest `core.factory_interleave` (standalone check with a planted route), plus `core.factory_run` and
`cli.envelope` as regressions

**Target Platform**: Windows x64 (of record), Linux and macOS (development)

**Project Type**: library function plus CLI subcommand

**Performance Goals**: order computation is O(N) for N ≤ 16 × 9999 positions; no other target

**Constraints**: one send at a time; no resend, no switch, no fallback; std::stable_sort only; no new `_WIN32`

**Scale/Scope**: 2..16 runs, at most 9999 cells each

## Constitution Check

- I Native toolchains: C++ and CMake only, Qt-free core. PASS.
- II Local-first, offline, deterministic: the order is a pure function of the seed and the plan. Nothing is sent
  without each run's existing consent and usage gates. PASS.
- III Modular engines and safe integrations: the interleave reuses `runFactory` and its gates and adds no route.
  PASS.
- V Proportionate verification: a planted-route check covers the order determinism, the stamps, resume, halt and the
  refusals. PASS.
- VII Provenance and privacy: records carry hashes and positions only. No prompt text is added. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3690-mg-3690-factory-interleaved-order/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/interleave-cli.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/factory.h          # Interleave, Order, readInterleave, makeOrder, runInterleave; RunOptions::onlyCell, ::interleave
src/ai/factory/factory_interleave.cpp     # plan reading, order, interleave runner
src/ai/factory/factory_run.cpp            # planRun pin, onlyCell work list, order stamp, envelope parameters
src/cli/factory_batch_cli.cpp             # `factory interleave`
tests/core_standalone/factory_interleave_check.cpp + tests/core/CMakeLists.txt   # core.factory_interleave
docs/cli/README.md                        # the command
```

**Structure Decision**: the code stays in the existing factory module. The new file holds the interleave logic only,
and the runner changes are small hooks.

## Complexity Tracking

None.
