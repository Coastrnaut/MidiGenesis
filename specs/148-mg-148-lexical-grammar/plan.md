# Implementation Plan: MG-148 Lexical grammar

**Branch**: `worktree-agent-a4e5c2c396632e70f` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/148-mg-148-lexical-grammar/spec.md`

## Summary

A hand-written, single-pass, bounded MGL lexer in the Qt-free core (`mg::mgl::lex`). It validates
UTF-8 first, then scans trivia (whitespace, `//` and `/* */` comments), keywords, identifiers,
symbol words (pitches/chords), integers, decimals, fractions (raw spelling with dots/tuplets),
strings with escapes and punctuation, attaching 1-based line/column (code points) and byte offset
to each token. Errors use the MG-147 `DiagnosticSink` (cap 100) and stable `mgl.lex.*` codes; a
deterministic token dump supports golden tests.

## Technical Context

**Language/Version**: C++20, MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_core` only (`mgl/diagnostic.h`, `mgl/ast.h` for `isValidUtf8`, `core/json.h` for string escaping in dumps)

**Storage**: N/A

**Testing**: `tests/unit/test_mgl_lexer.cpp` (QtTest, slots defined out of class), golden fixtures in `tests/fixtures/mgl/lex/`, robustness loop seeded by `mg::RandomStream`; Qt-free smoke appended to `tests/core_standalone/mgl_check.cpp`

**Target Platform**: Windows x64 native

**Project Type**: library module (`mg_core`)

**Performance Goals**: 1 MiB valid input < 1 s (linear scan, no backtracking beyond 3 characters)

**Constraints**: caps per FR-010; no recursion; no allocation proportional to anything but input size

**Scale/Scope**: 32 keywords, 17 token kinds, 13 diagnostic codes

## Constitution Check

| Principle | Status |
|---|---|
| I native toolchain | PASS |
| II offline deterministic core (no Qt, no I/O, deterministic output) | PASS |
| III modular (mgl module only) | PASS |
| IV adversarial input bounded (caps, fuzz loop) | PASS |
| V test-first (red-phase log before lexer.cpp) | PASS (planned) |
| VI honest claims | PASS |
| VII original code, MIT | PASS |

Post-design: PASS.

## Project Structure

```text
specs/148-mg-148-lexical-grammar/{plan,research,data-model,quickstart}.md, contracts/lexical-grammar.md
include/midigenesis/mgl/lexer.h         # TokenKind, Token, LexLimits, LexResult, lex, keywords, dumpTokens
src/mgl/lexer.cpp
tests/unit/test_mgl_lexer.cpp
tests/fixtures/mgl/lex/*.mgl + *.tokens  # golden cases
tests/fixtures/mgl/lex/errors.json       # malformed cases: input -> ["code@line:col", ...]
tests/core_standalone/mgl_check.cpp      # + lexer smoke
```

**Structure Decision**: same `mgl` module as MG-147; no CMake change (glob picks up `lexer.cpp`).

## Design Notes

- Two phases: (1) whole-input UTF-8 validation with location tracking; invalid → diagnostics, EOF only.
  (2) token scan over validated input.
- Location: `advance()` updates line on LF, on CR not followed by LF; column increments on non-continuation bytes.
- Word scanning: `[A-Za-z0-9_]` plus symbol chars `# + ( )`, `/` when followed by `A`-`G`, `-` when
  followed by a digit; a word containing any symbol char is a `Symbol`, otherwise keyword (exact match)
  or identifier.
- Number scanning: optional `-` + digits; `/digit` → fraction (+ dots unless the dot run is followed by a
  digit, + `t[A[:N]]`); `.digit` → decimal; glued letters/digits/`:`/`/` → `mgl.lex.malformed_number`.
- Golden dump uses `Json(text).dump()` for strings so escapes are unambiguous.

## Complexity Tracking

No violations.
