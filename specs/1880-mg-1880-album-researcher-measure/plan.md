# Implementation Plan: Album continuity percentiles (MG-1880)

**Branch**: `feat/r7-g147-album` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Core (Qt-free): `analysis::albumContinuity(tracks, options)` in a new `include/midigenesis/analysis/album_continuity.h`
/ `src/analysis/album/album_continuity.cpp` (schema `mg.album.continuity/1`). It measures the nine MG-759 join metrics
once per ordered pair of measured tracks (`measureSeam` under the all-free declaration, values only), then walks the
MG-765 control orders exactly as `albumSequence` does (lexicographic permutations up to 8 measured tracks; above,
`RandomStream(seed).substream("album-sequence")` Fisher-Yates shuffles of the identity, 100,000 samples) and places the
album order's per-metric mean among them. CLI: flag `--continuity` on `studio album sequence` adds `continuity`.
Test: G147 driver mode `continuity` -> `cli.studio.album_continuity_percentile`.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (album relations, random stream), mg_studio_cli
**Storage**: none (read-only) | **Testing**: CTest in-process driver | **Target Platform**: Windows x64 (+ Linux, macOS dev)
**Project Type**: library + CLI | **Performance Goals**: n(n-1) join measurements plus one pass over the controls
(9 metrics x n-1 joins per order) | **Constraints**: same control set as the sequence; Qt-free core; offline;
the CLI file names no seam pattern (governance.r6_seam_contract_frozen) | **Scale/Scope**: exhaustive <= 8 tracks
(40,320 orders), sampled 100,000 above

## Constitution Check

- Qt-free core, offline, deterministic for a seed. Pass.
- Advisory: descriptive positions, no quality claim, album unchanged. Pass.
- Frozen measures reused unchanged (MG-756 seam report via MG-759). Pass.
- Interfaces: the new flag is regenerated in the catalogues and interface index. Pass.
- No metric registry row (decision 325). Pass.

## Project Structure

```text
include/midigenesis/analysis/album_continuity.h   # ContinuityRow, ContinuityReport, albumContinuity, albumContinuityJson
src/analysis/album/album_continuity.cpp
src/cli/studio/studio_album_sequence.cpp          # --continuity
tests/cli/studio/album_g147/album_g147_check.cpp, tests/core/CMakeLists.txt, core-step-dropped-tests.tsv
generated: command-catalog.md, cli-reference.md, studio.py api block, interface-index.json
```

## Complexity Tracking

None.
