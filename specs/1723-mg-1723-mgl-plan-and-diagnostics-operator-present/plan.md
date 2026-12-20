# Implementation Plan: MGL lint shows each problem once; decompile writes whole tempos

**Branch**: `feat/g011-mgl` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

`mgl validate --lint` (text mode) collects the validation diagnostics and the lint findings, drops exact duplicates and
the validation lines a paired lint rule repeats on the same line, prints the rest, and ends with one summary line
`lint FILE errors=E warnings=W notes=N` counting what was printed. The decompiler rounds a tempo to the shortest decimal
(0 to 3 places) that compiles back to the same microseconds per quarter. The lint's strong-beat finding names a theme
note by the pitch name written in the MOTIF when there is one.

## Technical Context

**Language/Version**: C++20, CMake presets
**Primary Dependencies**: mg_core (src/mgl) and the midigenesis CLI (src/cli/mgl_cli.cpp); Qt-free
**Testing**: new CTest `backlog.cap_0264.ac01_lint_summary_counts_match` and `backlog.cap_0264.ac02_decompile_whole_tempo`
(one CMake script, tests/cli/mgl_lint_summary_mg1723.cmake, with planted plans under tests/fixtures/mgl/mg1723/); the
existing `mgl.cli.*lint*`, `mgl.cli.directive_no_effect*` and decompile round-trip tests must keep passing; docs
mg-verify blocks of ai-composer.md updated
**Target Platform**: Windows x64 of record; Linux, macOS development
**Project Type**: library + CLI
**Constraints**: exit codes unchanged; JSON output unchanged; round trips exact
**Scale/Scope**: mgl_cli.cpp (validate), decompiler.cpp (tempo), lint.cpp (note name), docs, versioning.md, one test file

## Constitution Check

- I C++/CMake only: PASS. II Qt-free deterministic core: PASS (pure text and number changes). III no engine change: PASS.
  IV MIDI correctness: tempo rounding only when the microseconds are identical: PASS. V own and touched tests: PASS.
  VI the summary counts exactly what is printed, no quality claim: PASS. VII no new data or provenance change: PASS.

## Project Structure

```text
src/cli/mgl_cli.cpp            cmdValidate: --lint text path collects, dedupes, prints, one summary
src/mgl/decompiler.cpp         tempo: shortest decimal (0..3 places) with identical microseconds
src/mgl/lint.cpp               strong-beat finding: written pitch name when the motif writes one
tests/cli/mgl_lint_summary_mg1723.cmake, tests/mgl/CMakeLists.txt, tests/fixtures/mgl/mg1723/*.mgl
docs/mgl/README.md, docs/guides/ai-composer.md, docs/mgl/grammar/versioning.md
```

## Design

1. Pairing table (CLI): `lint.directive.no_effect` covers `mgl.compile.no_effect`; `lint.theme.loop_length` covers
   `mgl.compile.theme_loop`, on the same source line. Exact duplicates: same severity, code, line, column and message.
2. The summary counts printed lines by severity; `flag:` and `skipped` lines are printed before it and not counted.
3. Tempo: for places 0..3, `round(bpm * 10^p) / 10^p`; the first whose `TempoChange::microsFromBpm` equals the file's
   value is written; otherwise the existing unrepresentable path.
4. Lint: the strong-beat rule knows the theme's MOTIF token k for note k when the theme is a plain (non-interval,
   untransformed) motif; that token is used as the note name, otherwise the sharp table.

## Complexity Tracking

None.
