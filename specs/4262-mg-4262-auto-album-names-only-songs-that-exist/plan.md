# Implementation Plan: The automatic album names only songs that exist (MG-4262)

**Branch**: `fix/mg-4262-4264-album-truth` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4262-mg-4262-auto-album-names-only-songs-that-exist/spec.md`

## Summary

The song loop already has one function that turns a song text into notes. Its error reaches the album only as a word in the run record. This
feature lets the same function give the line and the message, checks every text with it before the album run writes anything, takes a track
without a song out of the saved album, and gives the compiler's warnings of the final song to the four replies.

## Technical Context

**Language/Version**: C++20 (MSVC, presets windows-msvc-ninja)

**Primary Dependencies**: mg_core only; the two command programs and the app use it; the list of swaps of MG-4274
(`gen::EngineSwap`, `mgl::engineSwaps`, `gen::addEngineSwaps`, `gen::writeOverEngineSwaps`)

**Storage**: the run record of an album run gets optional fields, only when a song is missing or has a warning; the saved album is written as
before, without a song for a missing track; nothing stored is rewritten

**Testing**: one new CLI script on the person's way for the four commands, one new Qt-free check for the parts that a command cannot reach once
the first check exists; planted faults as patches outside the repository

**Target Platform**: Windows x64 is of record; Linux and macOS build the same code

**Project Type**: core library and CLI

**Performance Goals**: one more compile for each song text, well under a second each

**Constraints**: replies, songs and records without a mistake, a missing song and a warning stay byte for byte the same, apart from the number of swaps (FR-009); Qt-free core; offline

**Scale/Scope**: ten source files with a few lines each, no new source file, two new tests and new cases in the test of the panel

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- I, native toolchains and Qt-free core: the check and the marks are in the core. PASS
- II and III, offline by default, safe integrations: no connection, no provider, the check runs before any. PASS
- V, proportionate and honest verification: one test for each acceptance point, on the way a person uses it; planted faults. PASS
- VI, no unsupported claims: this feature removes a false success message. PASS
- VII, privacy: messages name only tracks and lines of the person's own brief. PASS
- Studio 2.0, durable composition: only draft branches are written, and a missing song never points to an old one. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4262-mg-4262-auto-album-names-only-songs-that-exist/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/album-truth.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/autonomy_loop.h, src/orchestration/autonomy/autonomy_loop.cpp   the check of one text; warnings of the final song
include/midigenesis/composer/autonomous_album.h, src/composer/autonomous_album.cpp                the check of all texts; missing tracks; track warnings
include/midigenesis/composer/album_loop_view.h, src/composer/album_loop_view.cpp                  the app's way uses the same check; the view of a stored run has both lists
src/gui/album_loop_panel.h, src/gui/album_loop_panel.cpp                                          the list "Missing songs and warnings"
src/cli/studio/studio_auto.cpp                                                                    refusal, warnings and new outcome in the replies; the catalog row of album-status
include/midigenesis/workspace/legacy_import.h, src/workspace/legacy_import.cpp                    swaps of a read song text
src/cli/studio/studio_album_export.cpp, src/cli_ws/ws_cli.cpp                                     warnings when a song is added to an album
tests/cli/studio/auto_album/album_names_real_songs.cmake                                          the four commands
tests/r6/autonomy/album/album_missing_track_check.cpp                                             a track without a song; the app's way; no request of a refused run
tests/gui/test_album_loop_panel.cpp                                                               the panel, and album-status for the same run
docs/cli/README.md, tests/resources/generated/reference/cli/                                      the new outcome and fields
```

**Structure Decision**: the check lives beside the loop that uses the text, so that the check and the run can never disagree about a text.

## Complexity Tracking

No departure from the constitution.
