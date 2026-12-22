# Implementation Plan: Masking, inversion, retrograde and melodic builder aliases (MG-2384, extends MG-223)

**Branch**: `feat/r7-g029-song` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/2384-mg-2384-extends-mg-223-motivic-transformation-library/spec.md`

## Summary

Add three lock-aware figure transforms (masking, inversion around a degree, retrograde) next to MG-223's twelve in
the Qt-free motif library, and a small alias table that resolves plain words to the 17 registered melodic builders (6
contour, 3 phrase pairs, 8 phrase forms) with their family. Library functions only: the strategy catalogue, its fixture
hashes and every golden stay unchanged. Two core tests, each with a planted fault.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), as the rest of mg_core
**Primary Dependencies**: none new; MG-223 `motif_transforms` (Figure, lock guard), `GeneratorRegistry::builtin()`
**Storage**: N/A (pure functions)
**Testing**: CTest through `mg_core_tests` (tests/generators); tests `backlog.r8_111.ac01`, `backlog.r8_111.ac02`
**Target Platform**: Windows x64 (record), Linux and macOS (dev)
**Project Type**: library inside mg_core
**Performance Goals**: N/A (figures of a few notes)
**Constraints**: Qt-free, deterministic; no catalogue, fixture or golden change; no metric registry rows; no provider
**Scale/Scope**: 3 transforms, 1 table of about 40 aliases, 2 tests

## Constitution Check

- Qt-free core (Principle I): new code lives in src/generators (mg_core) with standard headers only. PASS.
- Locks and fail-closed (Principle IV): masking and retrograde use MG-223's lock guard; inversion keeps locked
  degrees. PASS.
- Determinism and preserved fixtures (historical hashes): no strategy is added or changed. PASS.
- Offline default: no network, no provider. PASS.
- Tests with planted faults (honesty rules): each test has a planted control, recorded in tasks.md. PASS.

Re-check after Phase 1: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2384-mg-2384-extends-mg-223-motivic-transformation-library/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/motif-mask-invert-retrograde-aliases.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/generators/motif_transforms.h   # + maskFigure, invertFigure, retrogradeFigure
src/generators/motif_transforms.cpp                 # their bodies (MG-223 lock guard)
include/midigenesis/generators/builder_aliases.h    # new: BuilderAlias, builderAliases(), resolveBuilder()
src/generators/builder_aliases.cpp                  # new: the table and the normalising lookup
tests/core_standalone/mg2384_motif_aliases.cpp      # new: cases ac01 (aliases) and ac02 (transforms)
tests/generators/CMakeLists.txt                     # register mg_core_tests program + two tests
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # two rows (backlog.* in the core build)
```

**Structure Decision**: extend MG-223's header for the transforms (they share Figure and the guard); a separate small
file for the alias table, which reads the catalogue and is not a transform.

## Complexity Tracking

None.
