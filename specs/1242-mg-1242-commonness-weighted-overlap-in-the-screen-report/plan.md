# Implementation Plan: Commonness-weighted overlap in the screen report

**Branch**: `feat/mg-1241-1245-screen` (group) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1242-mg-1242-commonness-weighted-overlap-in-the-screen-report/spec.md`

## Summary

`ScreenOptions` gains an optional background corpus (`ScreenSource` list, same provenance and label rules). The report
builder fingerprints every background piece's screened lines with the shipped MG-085 `fingerprint` (n = 6), counts the
document frequency of each n-gram, and for every match divides the summed weights of the shared n-grams by the summed
weights of the reference line's n-grams. A `weighting` block is always written. The references manifest may carry
`background: [{label, provenance, file}]`, loaded like the sources.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets).

**Primary Dependencies**: mg_core analysis (`originality_screen`, MG-085 `fingerprint`).

**Storage**: none.

**Testing**: `core.screen_weighted` (case `weighted` of `screen_modes_check`), `cli.screen_weighted` (case `weighted` of
`tests/cli/studio/screen/screen_modes.cmake` with a fixture manifest `tests/fixtures/screen_modes/refs_background.json`
and synthetic MGL background pieces). The MG-669 golden is regenerated (adds `weighting`).

**Target Platform**: Windows x64 of record; Linux and macOS CI.

**Project Type**: library + CLI.

**Performance Goals**: at most 64 background pieces; set lookups over sorted vectors, well under one second.

**Constraints**: offline, deterministic (natural log of exact ratios, rounded to 6 decimals), Qt-free.

**Scale/Scope**: background limited to 64 pieces, labels 1..128 bytes (MG-669 limits reused).

## Constitution Check

- I: C++/CMake only. PASS.  II: deterministic, offline. PASS.  III: reuses the MG-085 fingerprint, no new n-gram
  code. PASS.  IV: reads files through existing importers. PASS.  V: planted pass/fail per acceptance row. PASS.
- Re-check after design: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1242-mg-1242-commonness-weighted-overlap-in-the-screen-report/
├── plan.md  research.md  data-model.md  quickstart.md  contracts/screen-weighting.md  tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/originality_screen.h   # ScreenOptions::background
src/analysis/originality_screen.cpp                 # weights, weighted_overlap, weighting block
src/cli/studio/studio_screen.cpp                    # manifest `background`
tests/core_standalone/screen_modes_check.cpp        # case weighted
tests/cli/studio/screen/screen_modes.cmake          # case weighted
tests/fixtures/screen_modes/refs_background.json, bg_scale_*.mgl   # synthetic background
tests/fixtures/r6_screen/golden_screen.json         # regenerated (weighting absent block)
```

**Structure Decision**: extend the MG-1241 files; one case each in the shared check program and CLI script.

## Complexity Tracking

None.
