# Implementation Plan: MG-150 Semantic validation

**Branch**: `worktree-agent-a4e5c2c396632e70f` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

`mg::mgl::validateSemantics(const Document&, const SemanticOptions&)` runs a fixed sequence of passes
over the AST: symbol tables with duplicate detection, reference resolution with nearest-name hints,
engine and parameter contracts via `gen::GeneratorRegistry`, key/scale/chord resolution via
`mg::theory`, range checks, contradiction checks, and cycle detection plus dependency ordering over the
functional graphs (each track follows at most one track; each theme derives from at most one theme).
All passes are iterative; diagnostics carry JSON paths and source locations.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_core` only — `generators/math.h` (registry), `theory/theory.h`, `core/score.h` (`roleFromName`), `mgl/ast.h`

**Storage**: N/A

**Testing**: `tests/unit/test_mgl_semantic.cpp` (QtTest, out-of-line slots), manifest `tests/fixtures/mgl/semantic/cases.json` (text plan → expected `code@path`), registry injection, 1000-node chain/cycle tests; Qt-free smoke in `mgl_check.cpp`

**Target Platform**: Windows x64

**Project Type**: library module

**Performance Goals**: reference plan < 1 ms; 1000-track chain < 1 s

**Constraints**: no recursion over references; read-only registry; no I/O

**Scale/Scope**: ~25 diagnostic codes, 7 passes

## Constitution Check

I PASS; II PASS (core only, deterministic order); III PASS (mgl depends on generators/theory inside mg_core; no Qt); IV PASS (bounded, iterative); V PASS (planned red log); VI PASS (warnings vs errors explicit); VII PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/mgl/semantic.h   # SemanticOptions, SymbolTable, SemanticResult, validateSemantics, pitchToMidi, nearestName
src/mgl/semantic.cpp
tests/unit/test_mgl_semantic.cpp
tests/fixtures/mgl/semantic/cases.json
tests/core_standalone/mgl_check.cpp  # + semantic smoke
```

**Structure Decision**: same `mgl` module.

## Design Notes

- Pass order (deterministic): header/time values → key → sections → harmonies → themes → tracks → cycles/order.
- Name lookup: `std::map<std::string, std::size_t>` per kind, first declaration wins; duplicates reported.
- Engine: `registry.contains(id)`; `enabled(id)`; `info(id).params` → name set and min/max per `ParamSpec`.
- Roles: `mg::roleFromName(role)`; mismatch warning when the engine's `roles` list is non-empty and lacks it.
- Cycles: for each node, walk successor pointers with a per-walk stamp (colour array); O(n). A cycle is reported at its first node in declaration order; message lists names in walk order closing on the start.
- Dependency order: Kahn over reversed edges, ties broken by declaration index.

## Complexity Tracking

No violations.
