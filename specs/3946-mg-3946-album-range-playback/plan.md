# Implementation Plan: The album panel plays the selected boundary range

**Branch**: `feat/mg-3940-3946-studio-parts` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3946-mg-3946-album-range-playback/spec.md`

## Summary

The album panel (MG-1414) gets a boundary list for the selected album track. It reads the track's song version the way
`studio album boundaries` does (`ws::AlbumService::exportInputs` on the head album) and builds the rows from the core
MG-1422 `analysis::boundaryReport`. Selecting row k takes `analysis::boundaryPlayRange(song, report, k)` (default two
bars around) and loads `analysis::boundaryExcerpt` into the studio's one transport (MG-512) as an audition, then plays
it; a 25 ms timer stops it once the playhead reaches the range's length (end minus start time). An audio-output check
runs before anything is loaded; with no output, or no transport, the play is refused in words. No core change.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: Qt 6 Widgets; mg_core `mg::analysis` boundary report (MG-1422), `ws::AlbumService`; mg_qtsupport
`qt::TransportService` (MG-512)
**Storage**: none (reads the album head and the track's song version)
**Testing**: QtTest offscreen `tests/gui/test_album_range_playback.cpp` (tests/gui glob, mg_studio_tests); an album built
through the panel's own commands from an MGL plan the test writes to a temporary folder; `qt::TransportService(false)`
(logical playback, no sound); the device check seam for the refusal
**Target Platform**: Windows x64 of record; Linux and macOS builds unchanged
**Project Type**: desktop application (studio)
**Performance Goals**: one report per track selection; one excerpt render per play (the transport's render cache applies)
**Constraints**: mg_core unchanged; nothing written to the song or album; the transport is claimed only after the check
**Scale/Scope**: src/gui/album_panel.h/.cpp, one line in src/gui/studio_shell.cpp, one new test file

## Constitution Check

- I Native toolchains: no new tool. PASS
- II Local-first, offline core: no core change, no network, nothing sent. PASS
- III Modular, safe integrations: one player owner at a time (MG-512); the audition claims it and releases on refusal. PASS
- IV MIDI correctness: plays the core's excerpt as it is. PASS
- V Proportionate verification: one offscreen test; test_album_panel stays. PASS
- VI Honest quality: no listening claim; the tests use logical playback; real speaker checks stay the owner's. PASS
- VII Privacy: nothing stored or sent. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
specs/3946-mg-3946-album-range-playback/  spec, plan, research, data-model, quickstart, tasks, contracts/, checklists/
src/gui/album_panel.h, .cpp               # boundary list, play, stop at the range end, device check
src/gui/studio_shell.cpp                  # the docked album panel gets the studio transport
tests/gui/test_album_range_playback.cpp   # new offscreen test
```

**Structure Decision**: the row wording is a static function of the panel so the test can compare it with the core
report entry by entry.

## Complexity Tracking

None.
