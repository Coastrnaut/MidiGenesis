# Implementation Plan: MG-147 MGL design contract

**Branch**: `worktree-agent-a4e5c2c396632e70f` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/147-mg-147-mgl-design-contract/spec.md`

## Summary

Introduce the Music Genesis Language (MGL) module in the Qt-free core: a versioned, typed AST
(`mg::mgl::Document`) for composition *plans* (title, PPQ, pickup, tempo/meter lists, key, sections,
harmony progressions, themes, tracks), a strict closed-schema JSON loader that collects bounded,
deterministic diagnostics with JSON paths, and a deterministic canonical JSON dump. The AST reuses
`mg::Rational`, `mg::Tick` and the key-signature vocabulary of the existing core and holds no note or
controller events: `mg::Composition` stays the only score of record and the future compile target
(MG-157). The contract (`contracts/mgl-ast-v1.md`) also fixes the readable text form of every node
for the lexer (MG-148) and parser (MG-149).

## Technical Context

**Language/Version**: C++20, MSVC x64 (/W4 /WX via `mg_apply_flags`)

**Primary Dependencies**: existing `mg_core` only (`core/json.h`, `core/time.h`, `core/result.h`); no new third-party code

**Storage**: N/A (documents are in-memory strings; file I/O stays with callers)

**Testing**: QtTest unit suite `tests/unit/test_mgl_ast.cpp` (auto-globbed) + Qt-free executable `tests/core_standalone/mgl_check.cpp` registered as CTest `core.mgl_standalone` in all presets

**Target Platform**: native Windows x64

**Project Type**: library module inside `mg_core`

**Performance Goals**: load + validate of a 1 MiB document < 1 s; typical plan (< 10 KiB) < 5 ms

**Constraints**: no Qt in `src/mgl`, no network, no filesystem access in the library, bounded resources (1 MiB, depth 32, 100000 elements, 100 diagnostics)

**Scale/Scope**: ~13 node types, ~45 fields; fixtures: 3 valid, 14+ invalid

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| I Native toolchain | C++20/MSVC/CMake presets only | PASS |
| II Local-first deterministic core | MGL in `mg_core`, no Qt, no network; canonical dump deterministic (sorted keys) | PASS |
| III Modular engines | New `mgl` module added to `MG_CORE_MODULES`; depends on core only (generators used from MG-150) | PASS |
| IV Verified MIDI correctness | No MIDI/score mutation; adversarial JSON fixtures with bounded allocation | PASS |
| V Test-first evidence | Red-phase build log recorded before implementation; Debug/Release/core CTest | PASS (planned) |
| VI Honest claims | Contract states MGL is not a learned tokenizer; no quality claims | PASS |
| VII Provenance/license | Original code, MIT; no third-party grammar copied | PASS |

Post-design re-check: PASS (no violations; Complexity Tracking empty).

## Project Structure

### Documentation (this feature)

```text
specs/147-mg-147-mgl-design-contract/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/mgl-ast-v1.md     # JSON schema v1 + text-syntax mapping + diagnostic codes
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/
├── diagnostic.h     # Severity, SourceLocation, Diagnostic, DiagnosticSink, formatDiagnostic
└── ast.h            # kMglVersion, Duration, BeatPosition, nodes, Document, LoadLimits, loadJson/fromJson/toJson/dumpCanonical
src/mgl/
├── diagnostic.cpp
├── notation.cpp     # Duration/BeatPosition/pitch/chord/identifier notation parse + print
└── ast_json.cpp     # strict loader + canonical serializer
src/CMakeLists.txt   # add `mgl` to MG_CORE_MODULES
tests/unit/test_mgl_ast.cpp
tests/core_standalone/mgl_check.cpp      # Qt-free check (core preset)
tests/CMakeLists.txt                     # add core.mgl_standalone
tests/fixtures/mgl/valid/*.json          # canonical documents (byte-identical re-dump)
tests/fixtures/mgl/invalid/*.json + invalid/expected.json   # file -> {code, path}
```

**Structure Decision**: MGL is a new `mg_core` module (`include/midigenesis/mgl`, `src/mgl`) in the
same pattern as `theory`, `generators` etc.; the CMake glob loop picks it up once named in
`MG_CORE_MODULES`. The architecture check in `src/CMakeLists.txt` keeps guarding against Qt.

## Design Notes

- **Loader**: size check before parsing (`mgl.schema.too_large`), then `Json::parse` with MGL limits
  (depth 32, 100000 elements); parser failures map to `mgl.schema.too_deep`, `too_many_elements` or
  `json_parse`. Schema walk visits fields in sorted order (std::map), so diagnostics are deterministic.
- **Strictness**: every object has a closed field set; unknown → `mgl.schema.unknown_field`; `null`
  for optional → `mgl.schema.null_value`; version checked first and, if wrong, loading stops.
- **Canonical form**: optional fields omitted when unset; enums lowercase; durations reduced with
  explicit tuplet ratio; output `Json::dump(2)` + `\n`.
- **No competing score**: `static_assert`s on field types and a conformance test over `toJson` keys.
- **Forward compatibility**: node structs carry `SourceLocation loc` (not serialized) for MG-148+.
  New fields in later features bump nothing as long as they are optional; incompatible changes bump
  `mgl_version` and add a migration (MG-156).

## Complexity Tracking

No violations.
