# Implementation Plan: Auto album records an album revision (E32 album route)

**Branch**: `feat/mg-1108-1137-studio` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1111-mg-1111-auto-album-records-album-revision/spec.md`

## Summary

At the end of every auto album run with tracks, the album loop (mg_core, `AutonomousAlbum::run`) commits the brief's
album, with each track's `branch` set to the id of the branch in `track_branches`, as the next album revision through
the existing album store (`ws::AlbumService::commit`, base = current head token or ""), authored as the person. The run
result gains `album {revision, number}` and the `album_stop` record carries it. The CLI command needs no new flag; its
catalog output schema documents `album`. The E32 step list calls `album check` after a successful `auto album`; the C++
replay consumes that call when present. Tests: a new real-studio CLI test `cli.r6_auto_album_saves_album`, extra
checks in `core.r6_auto_album_loop`, an E32 replay case, and the E32 simulator/equivalence tests taught the new call.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); the E32 step list is the existing experiments Python (allowed
exception, scripts/experiments).

**Primary Dependencies**: mg_core (composer, workspace album store); midigenesis_ws (studio CLI); mg_evidence.

**Storage**: the workspace event store (album.committed events, mg.album.revision/1).

**Testing**: CTest: cmake -P CLI test against midigenesis_ws; mg_core_tests check programs; mg_evidence entry tests;
the research.* E32 Python tests (run when their pinned interpreter is present).

**Target Platform**: Windows x64 (record), Linux/macOS dev.

**Project Type**: library + CLI.

**Performance Goals**: one extra store transaction per album run (negligible).

**Constraints**: offline, deterministic results (no wall-clock value in results or records), Qt-free core, MG-746
guard unchanged, main unchanged, nothing promoted.

**Scale/Scope**: 0..16 tracks per album.

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains | PASS: MSVC/CMake only; no new tool. |
| II Local-first, offline, deterministic core | PASS: album write in mg_core through the store, no network, no file I/O; the result holds the token (album hash over canonical bytes), no time value. |
| III Modular engines | PASS: reuses AlbumService; no copy of album logic. |
| IV MIDI correctness | N/A (no MIDI change). |
| V Test-first evidence | PASS: tests named per FR/SC; written before the code change and run through the token. |
| VI Honest claims | PASS: no quality claim; the album step records state only. |
| VII Provenance/privacy | PASS: no credentials, no provider. |
| Studio 2.0 durable composition | PASS: one atomic validated album commit with stale-revision refusal (store rule); autonomous work stays on draft branches; no promotion. The album write is an owner-approved exception to "never changes the stored album" (owner 2026-12-10, "Auto album saves an album"); the header comment states it. |

## Project Structure

### Documentation (this feature)

```text
specs/1111-mg-1111-auto-album-records-album-revision/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/auto-album-saves-album.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/composer/autonomous_album.h   # AlbumRun::album (token, number); header comment
src/composer/autonomous_album.cpp                  # commit the album before album_stop; toJson album member
src/cli/studio/studio_auto.cpp                     # kAlbumOutput documents album
tests/r6/autonomy/album/auto_album_loop_check.cpp  # core: stored album names track branch ids; rerun equal; no_tracks none
tests/r6/autonomy/album/auto_album_saves_album_cli.cmake  # new real-studio CLI test
tests/cli/CMakeLists.txt                           # register cli.r6_auto_album_saves_album
scripts/experiments/e32/analysis.py                # album step after auto album
tools/evidence/entries/e32.cpp                     # replay consumes the optional album step
tests/r6/e32/test_e32.py, test_e32_entry.py        # simulator answers album check; argv comparison
tests/evidence/entries/test_entries.cpp (or e32 case) # replay with and without the album step
```

src/workspace/album_store.cpp needs no change (commit already validates branches, refuses stale bases and assistants).

**Structure Decision**: single project, existing folders.

## Complexity Tracking

None.
