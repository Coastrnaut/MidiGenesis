# Implementation Plan: Adding a song to an album keeps the planned key, tempo and energy (MG-4154)

**Branch**: `fix/album-job-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4154-mg-4154-album-keeps-planned-values/spec.md`

## Summary

`AlbumService::addTrack` writes the song's key, tempo and energy over a planned slot (src/workspace/album_store.cpp:190-192).
The fix keeps the plan and stores the song's values in a new optional track field `song` {key, tempo, energy, revision}
of mg.album/1, written only when known so albums stored before keep their bytes. A plan entry (planned or unknown, song
version, song values, named differences) is added to the add-track result and, as a `plan` list beside the record, to
`studio album stage`. The stage help gains one sentence on where the real key comes from. One Qt-free in-process test
program drives the user's command line (`studio album ...`) over the 14 planted cases and checks each AC with a planted
fault.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)

**Primary Dependencies**: mg_core (composer/album, workspace/album_store), mg_studio_cli (studio album commands)

**Storage**: album revision events in the workspace store (payload = canonical album JSON)

**Testing**: CTest; one program `album_planned_check` inside mg_core_tests, synthetic fixtures only

**Target Platform**: Windows x64 of record; Linux and macOS through CI

**Project Type**: desktop app + CLI over a Qt-free core

**Performance Goals**: none beyond today's (a few tracks per album)

**Constraints**: Qt-free core; offline; no MGL schema or grammar change; MG-3824 fixture files and hashes unchanged;
stage record mg.album.stage/2 bytes unchanged

**Scale/Scope**: ~5 source files, 1 test program, 4 CTest names

## Constitution Check

| Principle | Check | Result |
|-----------|-------|--------|
| I Native toolchains | C++/CMake only, no new tool | pass |
| II Offline deterministic core | album code stays in mg_core, no Qt, no network, no I/O | pass |
| III Modular, safe integrations | no provider path touched | pass |
| IV Verified MIDI correctness | no MIDI write path changed | pass |
| V Proportionate verification | one test per AC, each with its planted fault | pass |
| VI Honest quality claims | differences are facts (plan vs song), no quality judgement; energy shown, never named | pass |
| VII Provenance, privacy, licence | synthetic fixtures already in the repo; no copied music | pass |

Post-design re-check: unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/4154-mg-4154-album-keeps-planned-values/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/album-track-song.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/composer/album.h       Track::song (optional SongValues); planEntry helpers
src/composer/album.cpp                     JSON write/read of "song"; validate; planEntry / planEntryToJson
include/midigenesis/workspace/album_store.h  addTrack comment (keeps the plan)
src/workspace/album_store.cpp              addTrack keeps planned values, stores song values + revision
src/cli/studio/studio_album_export.cpp     add-track result carries "plan" entry
src/cli/studio/studio_album_stage.cpp      "plan" list beside the record; help sentence on the real key
tests/cli/studio/album_planned/album_planned_check.cpp   modes planted | old | help | together
tests/core/CMakeLists.txt                  registration (4 CTest names)
```

**Structure Decision**: follow the existing album_g146 test layout (source under tests/cli/studio, program registered
in tests/core/CMakeLists.txt inside mg_core_tests, linked with mg_studio_cli and mg_core).

## Complexity Tracking

None.
