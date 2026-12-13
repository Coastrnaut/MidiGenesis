# Implementation Plan: MG-1473

**Spec**: [spec.md](spec.md) · **Date**: 2026-12-13

Core (Qt-free): new `include/midigenesis/generators/restyle.h`, `src/generators/restyle.cpp` (barRelation, restyleBars)
on top of `gen::vary`. CLI `restyle` in `src/cli/main.cpp`, README row. Tests: `tests/core_standalone/restyle_check.cpp`
(`core.melody.restyle_bars_keeps_relations`), `tests/cli/restyle.cmake` (`cli.restyle`).
