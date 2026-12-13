# Implementation Plan: MG-1469

**Spec**: [spec.md](spec.md) · **Date**: 2026-12-13

Core (Qt-free): new `include/midigenesis/generators/harmonize.h`, `src/generators/harmonize.cpp` (isStrongBeat,
harmonizeMelody, chordTrackNotes) using `theory::grammarFor`, `romanToChord`. CLI `harmonize` in `src/cli/main.cpp`,
README row. Order sites: one sort row. Tests: `tests/core_standalone/harmonize_check.cpp` (`core.harmony.harmonize_melody`
in tests/generators/CMakeLists.txt), `tests/cli/harmonize.cmake` (`cli.harmonize`).
