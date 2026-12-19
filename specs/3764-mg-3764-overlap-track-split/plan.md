# Implementation Plan: _overlap tracks no longer split lanes on export

**Branch**: `feat/mg-3742-3764-export` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

The MGL decompiler gains `DecompileOptions{overlapLanes}` (default true: today's MG-665 split) on its three public entry
points. With `overlapLanes = false` each track's notes are first resolved per pitch in (start, pitch, id) order: an
earlier note that a later same-pitch note starts inside is shortened to end at that start, and an earlier note that
starts on the same tick is left out; the resolved notes then all fit lane 0, so no overflow lane is made. Two new
warning kinds count the changes. `mgl decompile` passes `overlapLanes = has("overlap-lanes")`.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core MGL decompiler (include/midigenesis/mgl/decompiler.h)
**Storage**: files only
**Testing**: CTest `cli.mgl_decompile_overlap` (generated funk seed 7); planted two-note case in the Qt-free
`mgl.r6_decompile_overlap_lossless` check; existing `mgl.decompile` and round-trip checks unchanged
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: CLI over a Qt-free library
**Performance Goals**: one extra linear pass per track
**Constraints**: library default unchanged (FR-005); plans of songs without overlaps byte-identical (FR-004); mg_core Qt-free
**Scale/Scope**: songs up to the decompiler's existing limits

## Constitution Check

- II Deterministic core: the trim rule depends only on note order (start, pitch, id). PASS
- IV Verified MIDI correctness: a MIDI channel cannot sound two same-pitch notes at once; the trim matches what the
  MIDI export already does, and every change is counted, never silent. PASS
- V Proportionate verification: one CLI test, one planted core case, existing suites. PASS
- VII Provenance: a generated song and a planted song only. PASS

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/mgl/decompiler.h               # DecompileOptions; overloads with options
src/mgl/decompiler.cpp                             # trim pass, two report kinds, options plumbing
src/cli/mgl_cli.cpp                                # --overlap-lanes flag, usage line
tests/core_standalone/mgl_r6_decompile_overlap_check.cpp  # planted two-note case
tests/cli/mgl_decompile_overlap.cmake, tests/mgl/CMakeLists.txt  # CLI test
```

**Structure Decision**: extend the decompiler; no new target.

## Complexity Tracking

None.
