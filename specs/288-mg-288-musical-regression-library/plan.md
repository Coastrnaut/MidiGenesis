# Implementation Plan: MG-288 Musical regression library

**Branch**: `worktree-agent-abe3da7f7b44b00c3` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a Qt-free regression library of original, hand-constructed musical cases (`tests/support/regression_library.h`)
and a test tool (`tests/tools/regression_tool.cpp`, links `mg_core` only). The tool recomputes every case,
compares pinned expectations against the latest pin version (`tests/fixtures/regression/library_vN.txt`),
evaluates code-defined contrasts (metric, direction, margin, justification) and intentional-exception checks,
cross-checks generator cases against the existing round-1 baseline hashes (read, never copied), and offers a
versioned re-pin that requires a reason and never overwrites. CTest entries run in Debug, Release and the
core-only preset. No production source changes.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core only: `analysis::computeAllMetrics`, `interpretMetric`, `midi::compositionToSmf`/`writeSmf`/`readSmf`/`smfToComposition`, `sha256Hex`, `gen::composeSong`, `gen::GeneratorRegistry::builtin()` + `catalogFingerprint`, `mgl::parseText`/`compile`, `evo::mutate`/`crossover`/`evolve`; reuses `tests/support/metric_reference_fixtures.h` (fxBase, fxTrack, fxNote, fxCMajorSong, fxDissonantCluster)

**Storage**: text pin files under `tests/fixtures/regression/`

**Testing**: CTest `core.regression_library` (check), `core.regression_selftest` (perturbations + tampered copy must fail), `core.regression_repin_no_reason` (WILL_FAIL), `core.regression_repin_new` + `core.regression_repin_exists` (writes into the build tree only; the second must refuse); all existing gates unchanged

**Target Platform**: Windows x64 native (Debug, Release, core-only Debug)

**Project Type**: test tooling over the core library

**Performance Goals**: library check under 120 s in Debug (TIMEOUT 300 like `core.metric_baseline`)

**Constraints**: deterministic; no network; no Qt; no existing pin, baseline or fixture modified; contrasts not re-pinnable

**Scale/Scope**: about 16 hand-built cases, 6 categories, at least 12 contrasts, 3 exception checks, engine pins for generation, MGL, evolution and export

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: MSVC/CMake presets, new test executable |
| II Offline deterministic core | Pass: Qt-free, network-free, seeded engines; builds in core-only preset |
| III Modular engines | Pass: test-only additions, consumes public mg_core APIs |
| IV MIDI correctness | Pass: export round trip of every hand-built case is byte-identical |
| V Test-first | Pass: red build at `.autonomy/evidence/MG-288/red-phase-build.log` (tool referenced before it exists) |
| VI Honest quality | Pass: contrasts pin metric behaviour, not musical quality; no listening claimed |
| VII Provenance | Pass: all musical material original; reasons for expectations cite existing register sources (S002, S014, S022) only where a convention is involved; no new source |

Post-design re-check: pass.

## Project Structure

```text
tests/support/regression_library.h          # new: cases, contrasts, exception checks, engine cases
tests/tools/regression_tool.cpp             # new: check | check-file | repin | report | selftest
tests/fixtures/regression/library_v1.txt    # new: version 1 pins (reason: initial pin)
tests/CMakeLists.txt                        # + regression_tool target and CTest entries (appended block)
docs/guides/regression-library.md          # new: categories, contrasts, exceptions, re-pin procedure, tolerance
docs/research/round2-musical-intelligence.md # + MG-288 note (sources, original material)
```

## Complexity Tracking

None.
