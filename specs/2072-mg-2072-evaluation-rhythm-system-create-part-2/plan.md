# Implementation Plan: Drum feel

**Branch**: `feat/b1000-ai-music-1` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

One function moves the hits of one drum track. The MGL compile calls it after locked notes are merged; the AI tool calls it on the
part it made.

## Technical Context

**Language/Version**: C++20, Qt-free core | **Testing**: a core check program, a CMake script for the command, `test_mcp_rhythm`
**Constraints**: default output byte for byte the same; same result on every platform; no regular expressions

## Constitution Check

| Principle | Status |
|---|---|
| I, II | Pass: C++ only, offline, drawn from the seed |
| III, IV | Pass: locked notes do not change |
| V Evidence | Pass: planted case; written, run deferred |
| VI Honest claims | Pass: "convention, not measured" in the help, the tool and the contract |
| VII Licence | Pass: no data set is used |

Post-design re-check: unchanged (pass).

## Design

1. `generators/drum_feel.h`: `applyDrumFeel(notes, timeMap, generalMidi, percent, seed)`. It works out the new start and velocity of
   each hit, keeps it in its bar, and then shortens a hit that would touch the next one of the same drum. If that next or previous
   hit is locked, the moved hit keeps its old start.
2. The shift is computed in whole numbers of ticks, rounded once, so that platforms agree.
3. `CompileOptions::drumFeelPercent` (0). In `compile`, after step 5, each unlocked drum or percussion track gets the function over all
   its cells together, so that locked hits are seen. Metadata `mgl.drum_feel`.
4. `replayPlan` gets the percentage as its last argument; `studio reproduce` reads it from the stored song.
5. `mgl compile --drum-feel`, `rhythm.drums` with `feel_percent`.

## Project Structure

```text
include/midigenesis/generators/drum_feel.h, src/generators/textures/drum_feel.cpp     # new
include/midigenesis/mgl/{compiler,replay}.h, src/mgl/{compiler,replay,diagnostic_registry}.cpp
src/cli/mgl_cli.cpp, src/cli/studio/studio_reproduce.cpp, src/mcp/tools/rhythm_tools.cpp
tests/engines/drum_feel_check.cpp, tests/cli/drum_feel_flag.cmake, tests/unit/test_mcp_rhythm.cpp
```

**Structure Decision**: no data-model.md; the table is in [contracts/drum-feel.md](contracts/drum-feel.md).
