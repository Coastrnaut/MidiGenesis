# Implementation Plan: Engine, analyzer and export metamorphic suite

**Branch**: `feat/mg-708-722-stats-validity` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/715-mg-715-engine-analyzer-and-export-metamorphic-suite/spec.md`

## Summary

Three Qt-free C++ check programs in `mg_core_tests` apply the MG-707 relation transforms to components: every enabled
engine of `gen::GeneratorRegistry::builtin()` (transposition equivariance with the same seed, range after
transposition), five analyzers (key estimate in both modes, the MG-753 span labeller per bar, `songContrastSegments`,
the development detector as motif finder) under transpose and time_shift, and the SMF round trip and MGL compile
under channel remap, track reorder, respelling and section reorder. Each program builds a verdict table, compares it
with a recorded JSON file next to it and fails on any missing, extra or differing verdict; `--write` regenerates the
file. A shared header `tests/r6/metamorphic/mt_verdicts.h` holds the table, its JSON form and the comparison.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), tests in `mg_core_tests` (`mg_test_program`)
**Primary Dependencies**: mg_core only: `analysis/metamorphic_relations.h` (MG-707 transforms), `generators/math.h`
(registry, catalog fixture input and seed), `analysis/key_estimate.h` (MG-736), `theory/checkers_harmony.h`
(`labelSpan`, MG-753), `analysis/metric_registry.h` (`songContrastSegments`), `analysis/development_detector.h`,
`midi/smf.h` (`compositionToSmf`, `writeSmf`, `readSmf`, `smfToComposition`), `mgl` parser/compiler
**Storage**: recorded verdict files `tests/r6/metamorphic/{engines,analyzers,export}/verdicts.json` (canonical JSON,
`dump(2)`, LF)
**Testing**: ctest `core.r6_mt_engines`, `core.r6_mt_analyzers`, `core.r6_mt_export` (PASS_REGULAR_EXPRESSION
`<check>: OK`, TIMEOUT 600); each program also checks a planted altered record is refused (SC-003)
**Target Platform**: Windows x64; Qt-free core (also builds in the core presets)
**Project Type**: test suites over the existing core library; no product code changes
**Performance Goals**: each suite under 120 s in Release on the agent machine (well inside TIMEOUT 600)
**Constraints**: offline; reads only the paths on its command line; no clock, no global random state; no `if` on
constant conditions (`if constexpr`)
**Scale/Scope**: about 250 engines x 2 relations; 25 songs x 5 analyzers x 2 relations x 2 parameters; 25 songs x 4
export relations

## Constitution Check

- Qt-free core: the checks link `mg_core` only (configure-time link check and `governance.qt_free_core` unchanged). PASS
- Offline / no providers / no spend: no network, no provider. PASS
- C++ and CMake tooling, no new Python: PASS
- No fabricated evidence: verdicts are computed; failing verdicts are recorded, never hidden. PASS
- Preserve historical fixtures: no fixture or golden changes; new files only. PASS

## Project Structure

### Documentation (this feature)

```text
specs/715-mg-715-engine-analyzer-and-export-metamorphic-suite/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/verdicts.md
└── tasks.md
```

### Source Code (repository root)

```text
tests/r6/metamorphic/mt_verdicts.h                 (new: verdict table, JSON, compare, --write)
tests/r6/metamorphic/engines/engines_check.cpp     (new) + verdicts.json
tests/r6/metamorphic/analyzers/analyzers_check.cpp (new) + verdicts.json
tests/r6/metamorphic/export/export_check.cpp       (new) + verdicts.json
tests/core/CMakeLists.txt                          (+ three tests)
```

**Structure Decision**: tests only, beside the MG-707/711 metamorphic checks; the shared header follows
`mr_test_util.h` (whose song loader and in-test score are reused).

## Complexity Tracking

None.
