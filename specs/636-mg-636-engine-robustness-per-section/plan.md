# Implementation Plan: MG-636 Engine robustness per section

**Branch**: `feat/mg-636-engine-robustness` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/636-mg-636-engine-robustness-per-section/spec.md`

## Summary

Two engine call sites write whole songs section by section: the MGL compiler (`src/mgl/compiler.cpp`, step 4, shared
by CLI, MCP, workspace and studio) and the song engine (`src/generators/song.cpp`, `composeSong`, used by
`midigenesis generate`). Both abort the whole song on the first engine error. This feature adds one Qt-free core helper,
`gen::runWithFallback`, that runs the requested engine and, only when it fails, tries a fixed per-role fallback chain
with the same input, returning the notes plus a structured fallback record. Both call sites use it and announce every
fallback (`mgl.compile.engine_fallback` warning; compose report note printed by `generate`). Because the helper is
only reached on the path that used to fail, every song that compiles today is byte-identical.

The same header adds `gen::measureEngineLimits`, a deterministic probe of the catalogue fixture input that measures
each engine's minimum section bars (1..8) and minimum register span (0..fixture span, centred). `catalog_tool` gains
`limits-report` / `limits-check` writing and freshness-checking `docs/catalog/engine-limits.md`; `midigenesis catalog
ID` prints `min_section_bars=` and `min_register_span=`.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX)

**Primary Dependencies**: mg_core (generators, mgl); no Qt, no network in new code

**Storage**: N/A (derived data; one generated Markdown page)

**Testing**: CTest. New Qt-free check `core.engine_robustness` (tests/core_standalone/engine_robustness_check.cpp,
runs in every preset incl. core-only); new `catalog.engine_limits` freshness test (catalog_tool limits-check);
updated `TestMglCompiler::engineFailureAndClipping` (strict option keeps the old error; default falls back);
`cli.catalog_describe_limits` regex test. Regressions: `mgl`, `generators`, `catalog`, `corpus`, `lint`, `mcp`.

**Target Platform**: Windows x64

**Project Type**: desktop application with a Qt-free core library

**Performance Goals**: whole-catalogue measurement within the 600 s test timeout (target < 5 min); one engine < 2 s

**Constraints**: byte-identical output for currently compiling songs; fixtures.json hashes unchanged; minimal,
additive edits in `src/mgl/compiler.cpp` and `include/midigenesis/mgl/compiler.h` (MG-620/621 edit nearby)

**Scale/Scope**: 292 engines, 13 roles, 2 call sites

## Constitution Check

| Principle | Status |
|---|---|
| I. Native Windows toolchain | Pass: C++20/CMake presets only |
| II. Local-first, offline, deterministic core | Pass: helper in mg_core, deterministic for plan+seed+registry, no network |
| III. Modular engines, safe integrations | Pass: only registered engines; no engine algorithm changes |
| IV. Verified MIDI correctness | Pass: fallback notes go through the same clipping, note limit and validation as any cell |
| V. Test-first | Pass: core check and compiler test written first; red-phase log in .autonomy/evidence/MG-636/ |
| VI. Honest quality, no unsupported claims | Pass: limits are measured on one probe context and labelled so; fallback is never silent |
| VII. Provenance, privacy, license | Pass: no external material; no user data |
| Studio 2.0 durable composition | Pass: no new mutable score; compile result flows through the existing workspace commit path unchanged; locks untouched |

Post-design re-check: unchanged (all pass).

## Project Structure

### Documentation (this feature)

```text
specs/636-mg-636-engine-robustness-per-section/
  spec.md plan.md research.md data-model.md quickstart.md contracts/ checklists/ tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/generators/engine_limits.h   NEW  limits probe, fallback chain, runWithFallback
src/generators/engine_limits.cpp                 NEW
src/CMakeLists.txt                               +1 source line (mg_core)
include/midigenesis/generators/song.h            ComposeReport: appended `fallbacks` field
src/generators/song.cpp                          engine call uses runWithFallback; report note
include/midigenesis/mgl/compiler.h               CompileOptions: appended `engineFallback = true`
src/mgl/compiler.cpp                             step 4 engine call: localized replacement of the fail block
src/cli/main.cpp                                 catalog ID prints limits; generate prints fallback notes
tests/tools/catalog_tool.cpp                     limits-report / limits-check
tests/core_standalone/engine_robustness_check.cpp NEW Qt-free check
tests/unit/test_mgl_compiler.cpp                 engineFailureAndClipping: strict + default cases
tests/CMakeLists.txt                             register core.engine_robustness, catalog.engine_limits, cli test
docs/catalog/engine-limits.md                    NEW generated page; README link; docs/mgl or guide mention
```

**Structure Decision**: The helper lives beside the catalogue in `mg::gen` so both call sites (gen and mgl) share it
and the core-only build covers it.

## Data migration

None. No persisted format changes; the compile result gains warnings only on the path that used to fail.

## Thread / transaction boundaries

Pure functions on immutable registry data, called inside the existing compile (single thread, no shared state). The
workspace transaction that commits a compile is unchanged; a compile with fallbacks commits like any warning-bearing
compile.

## Complexity Tracking

None.
