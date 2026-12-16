# Implementation Plan: MG-2037

**Spec**: [spec.md](spec.md) · **Date**: 2026-12-13

`include/midigenesis/generators/generators.h` / `src/generators/melody.cpp`: PhrasePairOptions and the overload of
generatePhrasePair; `firstEndMoved` in the result. `src/generators/catalog.cpp`: opt-in `cadence_on_chord` on the three
phrase-pair engines. `src/mcp/tools/melody_tools.cpp`: `melody.phrase` input and output. Goldens: strategies.md rows
13-15, tool-catalog.md row of melody.phrase. Test `tests/core_standalone/half_cadence_chord_check.cpp`.
