# Implementation Plan: MG-2073

**Spec**: [spec.md](spec.md) · **Date**: 2026-12-12

## Design

Core (Qt-free): `gen::kicksFollowBass` in `src/generators/song.cpp` (declared in `include/midigenesis/generators/song.h`),
called from `composeSong` behind `drumsFollowBass`. CLI switch and `note:` lines in `src/cli/main.cpp`; package round
trip in `src/export/package.cpp`; README row.

## Files

`include/midigenesis/generators/song.h`, `src/generators/song.cpp`, `src/cli/main.cpp`, `src/export/package.cpp`,
`docs/cli/README.md`, `tests/core_standalone/drums_follow_bass_check.cpp`, `tests/generators/CMakeLists.txt`.
