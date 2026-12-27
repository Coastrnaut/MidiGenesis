# Implementation Plan: Browse and audition history without disturbing playback (MG-2479)

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free audition source in a new include/midigenesis/workspace/revision_audition.h and src/workspace/revision_audition.cpp:

- `struct PlaybackPosition { Tick tick = 0; bool playing = false; }` (plain value the studio passes in and gets back).
- `struct Audition { Snapshot version; Composition score; std::string label; PlaybackPosition resumeAt; bool isHead; }`.
- `Result<Audition> beginAudition(WorkspaceService&, std::string_view branch, std::string_view target, PlaybackPosition now)`:
  reads `snapshotAt(target)` (verified content, as `previewRestore` does), the branch head (for `isHead` and the label),
  writes nothing; label "Listening to version N of <branch>, saved <UTC>" (or "... (the current version)").
- `Result<AuditionEnd> endAudition(WorkspaceService&, std::string_view branch, const Audition&)`: returns the current head's
  score and `resumeAt` (the head may have moved; FR-003, edge case).
- `struct BrowseState { std::string headToken; std::string branchId; std::size_t undoDepth; PlaybackPosition position; std::size_t versionCount; std::vector<std::pair<std::string, std::string>> branchHeads; }`,
  `browseState(service, branch, position)` and `sameBrowseState(a, b)`: the oracle the tests use for FR-001.

Browsing itself is the existing `history` and `previewRestore` reads; the tests prove they leave the BrowseState and the store
unchanged. The studio's history window "Listen" button and handing the audition score to the transport (and back) are the
split MG-2479-gui (src/gui/mainwindow.cpp `restoreVersionInteractive` ~944, src/gui/global_transport_bar.*).

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `WorkspaceService::{snapshot, snapshotAt, history, undoState}` (service.h); `previewRestore` (revision_restore.h); `Composition`, `Tick` (core)

**Storage**: none (reads only)

**Testing**: CTest; new program `revision_audition_check` (tests/core_standalone/revision_audition_check.cpp) registered in tests/workspace_alternatives.cmake beside `workspace_revision_restore_core_check`

**Target Platform**: Windows x64 record; Linux and macOS build

**Project Type**: mg_core library (GUI in the split)

**Performance Goals**: one verified snapshot read per audition

**Constraints**: Qt-free, offline, writes nothing; restore remains the only path from an old version into the song

**Scale/Scope**: one header and source, one test program

## Constitution Check

- I/II: mg_core, no Qt, no network. PASS.
- Studio 2.0: single workspace service; an audition is not a competing mutable score (a read-only copy for playback, never committed). PASS.
- V/VI: planted browse that writes and planted audition that loads the old version rejected. PASS.

Re-check after design: PASS.

## Project Structure

```text
include/midigenesis/workspace/revision_audition.h
src/workspace/revision_audition.cpp          # mg_core glob (re-configure)
tests/core_standalone/revision_audition_check.cpp
tests/workspace_alternatives.cmake           # backlog.r8_206.* registration
```

## Splits

- **MG-2479-gui**: history window Listen/Stop listening, transport plays `Audition::score` and returns to the song at `resumeAt`; studio window slot.

## Complexity Tracking

None.
