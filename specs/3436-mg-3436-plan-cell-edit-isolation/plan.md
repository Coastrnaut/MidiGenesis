# Implementation Plan: Plan cell edit recompiles other cells byte-identically (MG-3436)

**Branch**: `feat/language-lane-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Add one small set of cell coordinates (track name plus file bars) to the MIDI file model, let the compiler name any plan
cell in those coordinates, and compare everything outside a cell as bytes. The compiler's output is not changed: cells
already draw from their own random streams, so the feature is the guard and the shared coordinates MG-3437 also uses.

## Technical Context

**Language/Version**: C++20, MSVC, Qt-free core. **Dependencies**: none new. **Storage**: none.

**Testing**: one core test program in `mg_core_tests`, registered beside the MG-1271 test (written, run deferred).

**Constraints**: no change to any compile or export byte; integer arithmetic only, so every platform agrees.

**Files**: `include/midigenesis/midi/smf_doc.h`, `src/midi/smf_doc.cpp`, `include/midigenesis/mgl/compiler.h`,
`src/mgl/compiler.cpp`, `tests/core_standalone/mgl_cell_isolation_check.cpp`, `tests/generators/CMakeLists.txt`.

## Constitution Check

| Rule | Result |
|---|---|
| Core stays free of Qt and network | Pass: pure functions over bytes and plans |
| Outputs deterministic, pinned hashes kept | Pass: no writer or generator change |
| No new Python, no new dependency | Pass |
| Spec Kit, one folder per feature | Pass |

## Research

| Decision | Why | Not chosen |
|---|---|---|
| File bars counted from 1 | a MIDI file does not mark its first bar as a pickup | MGL bar numbers in the file tool |
| Other tracks compared raw | strongest check, and no encoder is involved | re-encoding both files |
| Edited track compared with absolute ticks | a time difference after the cell may be split differently | ignoring the edited track |
| Note attribution by note start | the compiler assigns notes to cells by start | any event inside the bars, which hides changed controllers |

## Phases

1. Shared coordinates in the MIDI file model, committed alone so MG-3437 can take it.
2. Plan cell lookup in the compiler.
3. Test program with planted changes.
