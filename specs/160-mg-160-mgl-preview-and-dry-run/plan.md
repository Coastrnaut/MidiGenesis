# Implementation Plan: MG-160 MGL preview and dry run

**Branch**: `worktree-agent-a9d2d4b6b5aacb7bc` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/mgl/preview.h` + `src/mgl/preview.cpp`: `previewCompile(doc, options)` runs the static compiler
stages and builds a `ResourceEstimate`, planned changes against an optional base composition and the compile's lock/time-map
diagnostics, without calling a generator. `previewTransaction(project, tx, options)` is implemented in
`src/mgl/transaction.cpp` by running the MG-159 operation code in a dry-run mode (generation replaced by region bookkeeping)
on a copy, so the verdict cannot drift from `applyTransaction`.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_core` only — `mgl/semantic.h`, `mgl/timeline.h`, `mgl/arrangement.h`, `mgl/harmony.h`,
`mgl/motif.h`, `mgl/compiler.h` (limits, codes), `mgl/transaction.h` (`Project`, `Transaction`, `diffProjects` for plan paths).

**Testing**: `tests/unit/test_mgl_preview.cpp` (QtTest, out-of-line slots): counting generator registry (built from the
builtin catalog infos with counting functions); hand-computed estimate for `tests/fixtures/mgl/compile/exact.mgl` and
`tests/fixtures/mgl/transaction/project.mgl`; invalid plans give the compile's codes; base diffs for edited plans; lock
conflicts; upper bound ≥ compiled engine-cell note counts for fixtures and 40 random plans; dry-run verdict equals apply verdict
for the MG-159 scenarios and 60 random transactions with byte-identical inputs; 2,000-bar timing. Qt-free step in mgl_check.

**Target Platform**: Windows x64 (Debug, Release, core-only)

**Project Type**: library module (`src/mgl`)

**Performance Goals**: 2,000-bar, 8-track plan preview < 1 s Debug

**Constraints**: no Qt/I/O/network; MG-159 behaviour unchanged (dry-run flag only)

**Scale/Scope**: 1 header + 1 source, dry-run path in transaction.cpp, tests, contract §9.9

## Constitution Check

Qt-free, offline (PASS); deterministic, no clocks in reports (PASS); honest estimates labelled as bounds (PASS); locks
reported with the compile's codes (PASS); test-first (PASS). Post-design: PASS.

## Project Structure

```text
include/midigenesis/mgl/preview.h      # NEW: PreviewOptions, ResourceEstimate, PlannedChange, PreviewReport, previewCompile, previewTransaction
src/mgl/preview.cpp                    # NEW: previewCompile
src/mgl/transaction.cpp                # dry-run mode + previewTransaction
tests/unit/test_mgl_preview.cpp        # NEW
tests/core_standalone/mgl_check.cpp    # + MG-160 step
specs/147-.../contracts/mgl-ast-v1.md   # + §9.9
```

## Design Notes

- Estimate: bars/ticks/seconds from the arrangement; per cell: engine (non-empty) → engine cell, theme → theme cell with exact
  tiled note count (same tiling rule as the compiler), muted → muted; `engineNoteUpperBound += 32 × beats(cell)`.
- Base diff mirrors the compiler's base rules: time map equality, locked sections reproduced, locked chords reproduced by
  `applyHarmony` on a copy, locked tracks present (else errors with compile codes).
- Dry run: `Ctx{dryRun, changes}` threaded through the op functions; `replaceRegion` in dry run performs only the lock checks and
  records the region; `freshCompile` is skipped.

## Complexity Tracking

No violations.
