# Implementation Plan: The album stage record names each song's version and the bible it was made under (MG-4117)

**Branch**: `fix/album-job-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`studio album stage` writes version 3 of the record (mg.album.stage/3): each realised receipt names the song version it
measured and the bible of the album revision that stored that version (or "unknown"); the record names the head album
revision and says that the songs are their newest versions. `studio album stage --check FILE` reads a record file
through the existing reader and answers readable or the reason. Versions 1 and 2 stay readable with their rules.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)
**Primary Dependencies**: mg_core (composer/album_stage, composer/album), mg_studio_cli (studio album stage)
**Storage**: none new; reads the album history (album revisions) and the song branch heads
**Testing**: CTest; one in-process program `album_versions_check` in mg_core_tests on a memory workspace
**Target Platform**: Windows x64 of record; Linux and macOS through CI
**Project Type**: CLI over a Qt-free core
**Constraints**: Qt-free core; offline; no MGL change; the version 1 and 2 writers and readers keep their bytes and rules;
depends on MG-4154's stored song version (same branch)
**Scale/Scope**: 4 source files, 1 test program, 4 CTest names

## Constitution Check

| Principle | Check | Result |
|-----------|-------|--------|
| I Native toolchains | C++/CMake only | pass |
| II Offline deterministic core | the source finding is a pure function in mg_core over the album history | pass |
| III Safe integrations | no provider path | pass |
| IV MIDI correctness | no MIDI path | pass |
| V Proportionate verification | one test per AC with its planted fault | pass |
| VI Honest claims | "unknown" where the bible cannot be found; older revisions say the songs are today's | pass |
| VII Provenance | synthetic songs written by the test | pass |

Post-design: unchanged (pass).

## Project Structure

```text
include/midigenesis/composer/album_stage.h  kAlbumStageSchema3; SongReceipt::songVersion; StageRecord::albumHead;
                                            SongSource; songSources(); addStageVersions()
src/composer/album_stage.cpp                writer/reader of version 3; field list; v1/v2 unchanged
src/cli/studio/studio_album_stage.cpp       version 3 record, older-revision note, --check FILE; row songless
src/cli/studio/studio_core.cpp              exit code of album_stage.* refusals: 5 (validation)
tests/cli/studio/album_versions/album_versions_check.cpp   modes bible | versions | check | old
tests/core/CMakeLists.txt                   registration
```

## Complexity Tracking

`album stage` becomes songOptional with needsPersistentStore off so that `--check` opens no project; the handler itself
refuses a record request without `--project` (studio.host.no_persistent_store, as before). Reason: the ledger names the
form `studio album stage --check FILE`; a separate command would be simpler but would not match it.

## Fault in the code (moved from spec.md, reader ae11, 2026-12-23)

**Fault re-read on fb5dd0b012 (batch P)**: all three still present. `buildStageRecord` (src/composer/album_stage.cpp:203-205)
computes one bible hash from the album as it is now and writes it into every receipt. `AlbumService::trackSources`
(src/workspace/album_store.cpp:252) reads each branch's newest version also for an older album revision, and the version
id that `exportInputs` returns (:290) is dropped by `studio album stage`. `readStageRecord` (album_stage.cpp:313) is
called by tests only; the command has no way to check a file.
