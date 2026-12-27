# Implementation Plan: Album bible guard with one repair turn (MG-1984)

**Branch**: `feat/r7-g147-album` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Core (Qt-free): `include/midigenesis/composer/album_bible_guard.h` / `src/composer/album_bible_guard.cpp` (schema
`mg.album.bible_guard/1`). `BibleCandidate {album, songs}` (one optional song per track, album order);
`checkBible(candidate)` returns the ordered findings of the four checks (key: parseAlbumKey of the track key in the
bible keys and equal to the song's KeySignature; motif: named motif in the bible; register:
theory::instrumentForTrack(role, program) low..high for pitched parts; name: part names in the palette, motif names in
the bible). `guardBible(candidate, repair)` uses `kBibleGuardRepairTurns = 1`: with findings it calls `repair` once,
checks the result and stops. CLI: read-only `studio album bible-check [--album TOKEN]` in
`src/cli/studio/studio_album_bible_check.cpp`. Tests: G147 driver modes `bibleguard` (registered as
`backlog.cap_0417.ac01_guard_album_bible_one_repair_turn`) and `biblecheck` (`cli.studio.album_bible_check`).

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (album, theory instrument ranges), mg_studio_cli
**Storage**: none | **Testing**: CTest in-process driver with scripted repair steps | **Target Platform**: Windows x64
(+ Linux, macOS dev) | **Project Type**: library + CLI | **Constraints**: at most one repair call; no provider calls;
Qt-free core | **Scale/Scope**: up to 16 tracks

## Constitution Check

- Qt-free core; offline; no provider or spend (the repair step is the caller's). Pass.
- Bounded repair (one turn), no automatic resend. Pass.
- Read-only command, regenerated catalogues and interface index. Pass.
- No metric registry row (decision 325). Pass.

## Project Structure

```text
include/midigenesis/composer/album_bible_guard.h, src/composer/album_bible_guard.cpp
src/cli/studio/studio_album_bible_check.cpp, studio_core.h, studio_commands.cpp
tests/cli/studio/album_g147/album_g147_check.cpp, tests/core/CMakeLists.txt, core-step-dropped-tests.tsv,
tests/cli/studio/parity/parity-map.json; generated catalogues
```

## Complexity Tracking

None.
