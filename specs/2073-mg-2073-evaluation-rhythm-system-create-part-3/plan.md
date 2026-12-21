# Implementation Plan: MG-2073

**Spec**: [spec.md](spec.md) · **Date**: 2026-12-12, updated 2026-12-21

## Summary

Existing: `gen::kicksFollowBass` behind `drumsFollowBass`. New: `gen::drumsFollowParts` behind `drumsFollowParts`, which uses
the kick rule bar by bar, adds the chord rule and fits the closing fill. Both run in `composeSong` after all parts exist and
before groove and humanization.

## Technical Context

C++20, no new dependency, no random draw, time linear in the notes per bar. The switches are stored in the request JSON of
packages and projects only when on. Tests: CTest, `mg_core_tests drums_follow_bass_check`, `cli.beat_feel`.

## Constitution Check

Qt-free, offline and deterministic. Stored songs keep their notes (FR-008). The sync figure is a guard, not a judgement of quality.

## Files

- `include/midigenesis/generators/song.h`, `src/generators/song.cpp`
- `src/cli/main.cpp` (shared), `src/export/package.cpp` (shared), `docs/cli/README.md` (shared)
- `tests/core_standalone/drums_follow_bass_check.cpp`, `tests/generators/CMakeLists.txt`, `tests/cli/beat_feel.cmake`

## Decisions

- **A second switch, not a changed one.** A song stored with `drumsFollowBass` replays its notes. Rejected: a rule version
  inside the old switch, which needs the same stored field with a less clear name.
- **The metric `rhythm.cross_track_beat_sync` on the kicks and the bass.** Its documented range starts at 0.3. Rejected: the
  whole song, where pads and leads dilute the drums.
- **A follow-up, not part of this feature**: "Given the tools that make a song and the window, when a person asks for drums
  that follow the parts, then `drumsFollowParts` is set and the notes equal `generate --drums-follow-parts` for the same
  request."

Contract: [contracts/drums-follow-parts.md](contracts/drums-follow-parts.md).
