# Implementation Plan: plan check hints the ASCII accidental and names a too-deep reference chain (MG-2348)

**Branch**: `feat/spec-ahead-8` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Two text changes in the Qt-free MGL core, both on refused plans only: a sign-specific hint for `mgl.lex.non_ascii`, and
names in the `mgl.motif.too_deep` message. Codes, locations, limits and grammar are unchanged.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: none new | **Testing**: CTest (`cli/mgl_expect.cmake` CLI checks)
**Constraints**: mg_core Qt-free; valid plans byte-identical (MG-166 FR-006); diagnostics sanitized and capped (MG-166 FR-004)

## Real code read

- src/mgl/lexer.cpp:186-193: a byte >= 0x80 outside strings and comments gives `mgl.lex.non_ascii` with the hint "names
  and keywords are ASCII; put free text in a quoted string", then `advanceCodePoint()` (:79) skips the code point.
- src/mgl/motif.cpp:238-244 `tooDeep(depth, path, loc)`: `mgl.motif.too_deep`, "motif references nest deeper than 64
  levels", hint "flatten the chain of phrase/theme references"; called from `theme()` (:295, :306, theme FROM levels) and `phrase()` (:417, :430).
  `path_` (pushed at :420) is the current resolution chain (used by `cycle()` :199-222 for `mgl.motif.cycle`).
- src/theory/scales_chords.cpp:101-112: note names accept up to two accidentals, chord symbols (:201) only one.
- tests/fixtures/mgl/lex/errors.json pins codes and positions only (case `non_ascii_name`), not hints; read by
  tests/unit/test_mgl_lexer.cpp:143, CTest name `test_mgl_lexer` (tests/qt/CMakeLists.txt:17-20).
- tests/r6/mgl/diagnostics/locator-baseline.json counts too_deep locators, not messages.
- src/cli/mgl_cli.cpp:321 `cmdValidate` uses `mgl::checkPlan`, the one check shared with MCP `mgl.validate` (MG-831,
  `unit.r6_mcp_validate_matches_cli`, tests/mcp/CMakeLists.txt:164-175).
- tests/mgl/CMakeLists.txt:9-14 `mg_mgl_cli(name exit args)` runs `cli/mgl_expect.cmake` with an optional `-DREGEX=`.

## Design

1. lexer.cpp: before the generic hint, decode the 3-byte sequences E2 99 AF (U+266F), E2 99 AD (U+266D), E2 99 AE
   (U+266E) and pick the fixed hint from the spec's Clarifications; other code points keep today's hint.
2. motif.cpp `tooDeep`: take the item's kind and name; message becomes "references nest deeper than 64 levels: <start
   kind> '<start>' reaches <kind> '<name>'", where start is `path_.front()` (or the item itself when `path_` is empty).
   Hint unchanged. Names go through the existing sanitizer.
3. Tests: fixtures tests/fixtures/mgl/robust/{sharp,flat,natural,other}.mgl and chain70.mgl (P70 declared first, down to
   THEME T), chain64.mgl; register `backlog.r8_075.ac01` and `backlog.r8_075.ac02` in tests/mgl/CMakeLists.txt as
   cmake -P scripts over `midigenesis mgl validate` and `--json` (tests/mgl/cli/robust_hints.cmake).

## Constitution Check

Qt-free core: yes. Offline: yes. No grammar, stored-format, prompt template, metric or GUI change. PASS.

## Project Structure

src/mgl/lexer.cpp, src/mgl/motif.cpp, tests/fixtures/mgl/robust/*.mgl, tests/mgl/cli/robust_hints.cmake,
tests/mgl/CMakeLists.txt.
