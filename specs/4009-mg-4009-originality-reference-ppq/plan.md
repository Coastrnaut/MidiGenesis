# Implementation Plan: A reference melody given to the originality check can state its time grid (MG-4009)

**Branch**: set by the lead | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

## Summary

`ScreenSource` gets an optional grid. One function answers "which grid, and from where" for every use. The MCP tool passes the field on,
the album check passes the grid of the song.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang presets)
**Primary Dependencies**: none new; mg_core and mg_mcp
**Storage**: none; two new keys on each source of the report
**Testing**: one check over the MCP tool, with core cases for the album and for a reference with a song
**Target Platform**: Windows x64 of record; Linux and macOS
**Constraints**: the tool count and every other field of the catalogue stay
**Scale/Scope**: three source files

## Constitution Check

- Honest measurement: an assumption is named. Pass.
- Compatible interface: the field is optional. Pass.
- V: every criterion has a planted fault. Pass.

## Project Structure

```text
include/midigenesis/analysis/originality_screen.h   ScreenSource: optional ppq, with its rule in the comment
src/analysis/originality_screen.cpp                 sourcePpq :131, referenceSong :66, the bars :448, the check, the two keys
src/mcp/tools/inspection_tools.cpp                  the field, its limits, the description
src/analysis/album/album_duplicates.cpp             screenSide :108-112 passes the song's grid
tests/core_standalone/mg4009_screen_ppq_check.cpp, tests/originality_screen.cmake
tests/fixtures/mcp/interop/tools.catalog.txt and the generated lists, renewed by their tools
docs/mcp/README.md                                  the row of `score.screen`
```

**Structure Decision**: the grid belongs to the source, so no caller has to convert notes.

## Other work in the same files

MG-4006 (src/analysis/album/album_duplicates.cpp, other lines). Any order.

## Complexity Tracking

None.
