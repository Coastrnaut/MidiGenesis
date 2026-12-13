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
