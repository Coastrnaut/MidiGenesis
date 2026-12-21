# Implementation Plan: MG-1492

**Spec**: [spec.md](spec.md) · **Date**: 2026-12-12

## Design

`rhythm.apply` (`src/mcp/tools/rhythm_tools.cpp`): exactly one of `section`, `from_bar`/`to_bar`, `fill_before`. With
`fill_before` the transaction is `adjust_track(engine=strategy)`, `regenerate_phrase(from=to=fill bar)`,
`adjust_track(engine=<the plan's engine, or cleared>)`. The candidate and undo machinery is unchanged.
MCP catalog row and the AI boundary row for the new input. Qt-free core untouched.

## Files

`src/mcp/tools/rhythm_tools.cpp`, `tests/unit/test_mcp_rhythm.cpp` (slot `fillBeforeSectionLastBarOnly`),
`tests/qt/CMakeLists.txt` (named test), `tests/resources/generated/mcp/tool-catalog.md`,
`tests/ai/boundary/free-text-fields.tsv`.

## Technical Context

**Language**: C++20 · **Testing**: `backlog.cap_0161.ac01_drum_fill_last_bar_only` (Qt test, offscreen) · **Platform**: Windows x64
of record; Linux and macOS build the same code · **Constraints**: all-or-nothing transaction, no change to the plan's engine

## Constitution Check

| Principle | Status |
|---|---|
| I, II | Pass: core code stays Qt- and network-free; the result depends on project, strategy and seed only |
| III | Pass: no new engine; the existing transaction and candidate machinery |
| IV | Pass: every other bar keeps its notes exactly |
| V, VI | Pass: test with a fail check in quickstart.md; no claim about how good the fill is |
| VII | Pass: provenance names strategy, seed and bar |
