# Implementation Plan: shape, harmonize and restyle refuse a change that alters how region-locked bars sound

**Branch**: `feat/locks-central` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3937-mg-3937-shape-checks-heard-locks/spec.md`

## Summary

The three commands call the same function as the other commands of `src/cli/main.cpp` (`refuseLocked`), which now takes the code that is
printed. Their own comparison, `refuseLockViolations`, goes away. The refusals that come before it stay as they are.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake presets

**Primary Dependencies**: mg_core (`orchestration/lock_check`, `generators/textures/expression_generation`), the program `midigenesis`

**Storage**: no format changes

**Testing**: CTest `cli.locks_before_saving_commands` (new cases for the three commands), `cli.locks_before_saving_writers`; the CLI tests of
shape, harmonize and restyle unchanged

**Target Platform**: Windows x64 (of record), Linux, macOS

**Project Type**: command line over one Qt-free core

**Performance Goals**: one comparison of the song per run, as before

**Constraints**: codes and exit code unchanged (FR-002); same bytes for songs without locks (FR-005)

**Scale/Scope**: one function removed, three calls changed, one group of test cases

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I. Native toolchains: PASS
- II. Offline, deterministic core: PASS
- III. Modular engines: one rule in one place instead of two. PASS
- IV. MIDI correctness: outputs without locks unchanged. PASS
- V. Proportionate verification: each option refused and let through, planted faults. PASS
- VI. No unsupported claims: PASS
- VII. Provenance, privacy: PASS
- Locks enforced everywhere: this closes a gap. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3937-mg-3937-shape-checks-heard-locks/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/lock-violation.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
src/cli/main.cpp                                     # refuseLocked with a code; cmdShape, cmdHarmonize, cmdRestyle
tests/core_standalone/locks_before_saving_check.cpp  # cases for the three commands
```

**Structure Decision**: no new files in the product.

## Complexity Tracking

No violations.
