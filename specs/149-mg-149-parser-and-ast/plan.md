# Implementation Plan: MG-149 Parser and AST

**Branch**: `worktree-agent-a4e5c2c396632e70f` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Recursive-descent parser over the MG-148 token stream producing the MG-147 `Document` with source
locations. Recursion exists only for harmony repeat groups and is guarded by an explicit depth counter;
error recovery skips tokens iteratively with a bracket-balance counter. After a clean parse, the
canonical JSON is re-validated by the MG-147 schema loader so text and JSON share validation.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_core` (`mgl/lexer.h`, `mgl/ast.h`, `mgl/diagnostic.h`)

**Storage**: N/A

**Testing**: `tests/unit/test_mgl_parser.cpp` (QtTest, out-of-line slots); fixture pairs `tests/fixtures/mgl/text/*.mgl` ↔ `valid/*.json`; manifest `tests/fixtures/mgl/parse/errors.json`; Qt-free smoke in `mgl_check.cpp`

**Target Platform**: Windows x64

**Project Type**: library module

**Performance Goals**: reference plan < 1 ms; 1 MiB input < 1 s; refusal of deep/brace-bomb input < 1 s

**Constraints**: 8 nested repeat groups; diagnostics 100 (shared with lexer); no I/O

**Scale/Scope**: 10 statements, ~20 block items

## Constitution Check

I native: PASS. II offline deterministic, no Qt: PASS. III module boundary: PASS. IV adversarial input bounded: PASS. V test-first: PASS (planned red log). VI/VII: PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/mgl/parser.h     # ParseLimits, ParseResult, parseText, parseAny
src/mgl/parser.cpp
tests/unit/test_mgl_parser.cpp
tests/fixtures/mgl/text/time_and_groups.mgl     # twin of valid/time_and_groups.json
tests/fixtures/mgl/parse/errors.json            # malformed cases: input -> ["code@line:col"]
tests/core_standalone/mgl_check.cpp             # + parse smoke
```

**Structure Decision**: same `mgl` module; no CMake change.

## Design Notes

- `Parser` class: token cursor, `DiagnosticSink` seeded with lexer diagnostics, singleton-seen flags.
- Statement dispatch on keyword; unknown token → `mgl.parse.unexpected_token` (hint for lowercase keyword spellings) and `syncStatement()`.
- Blocks: `{ item (';')* ... }`; per-item dispatch; `syncItem()` stops at `;`, `}` (depth 0 relative) or an item keyword.
- Harmony: `bars := elem ('|' elem)*`, `elem := chord+ | '[' bars ']' [xN]`; depth guard reports `mgl.parse.too_deep` once and skips the group with a counter.
- Fractions validated per context: meter (`N/D` digits only, raw numerator/denominator kept), duration (`Duration::parse`), beat (`parseBeat`, no dots/tuplet).
- Final schema re-validation via `fromJson(toJson(doc))`.

## Complexity Tracking

No violations.
