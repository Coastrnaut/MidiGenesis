# Implementation Plan: Album arc, the deciding pair (MG-1421 part 1)

**Branch**: `feat/r7-g146-album` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Core (Qt-free): `album::orderFailureSites(profile, readings, margin)` in `include/midigenesis/composer/album.h` /
`src/composer/album.cpp`, beside `orderFailures`, `riseScore` and `archScore` and using the same tests, returns the sites
(rule, adjacent pair of positions) whose count is the profile score. `album::arcDecidingPair(album, readings, profile,
seed)` in `album_metrics.h/.cpp` walks the same compared orders as `arcBaseline` (exhaustive up to 8 tracks, else the
seeded sample) and returns the chosen order, the next best order and the deciding site. CLI: `--deciding-pair` on
`studio album arc` adds `deciding_pair`. Test: mode `deciding` of the G146 driver, `cli.studio.album_arc_deciding_pair`.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (album, album_metrics), mg_studio_cli
**Storage**: none (read-only) | **Testing**: CTest in-process driver | **Target Platform**: Windows x64 (+ Linux, macOS dev)
**Project Type**: library + CLI | **Performance Goals**: at most 2 x the arc check's own time (one extra walk)
**Constraints**: Qt-free core, deterministic, offline, MG-702 goldens unchanged | **Scale/Scope**: albums up to 8 tracks exhaustive, larger sampled

## Constitution Check

- Qt-free core: new code in mg_core uses no Qt. Pass.
- Offline and deterministic: seeded sample, no provider. Pass.
- Advisory, user approval: never reorders. Pass.
- Interfaces: new option regenerated in the catalogue, CLI reference, studio.py and interface index. Pass.
- No metric registry row (decision 325). Pass.

## Project Structure

```text
include/midigenesis/composer/album.h          # OrderFailureSite, orderFailureSites
src/composer/album.cpp
include/midigenesis/composer/album_metrics.h  # ArcDecidingPair, arcDecidingPair, arcDecidingPairJson
src/composer/album_metrics.cpp
src/cli/studio/studio_album_arc.cpp           # --deciding-pair
tests/cli/studio/album_g146/album_g146_check.cpp, tests/core/CMakeLists.txt, core-step-dropped-tests.tsv
generated: command-catalog.md, cli-reference.md, studio.py api block, interface-index.json
```

## Complexity Tracking

None.
