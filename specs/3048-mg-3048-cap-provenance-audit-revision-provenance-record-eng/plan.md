# Implementation Plan: Where a phrase came from (MG-3048)

**Branch**: `feat/g-reports` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

`ws::phraseLineage(service, version, track, bars)` walks every parent of a version back to the first one, compares the notes of the phrase
with those of the parents and lists the versions that changed them, with who made them, plus the declared references of the song and
whether the walk is closed. `ws::verifyPhraseLineage` compares a record with the workspace again and names what is false.
`studio song lineage` prints the record; `studio export --phrase TRACK:FROM-TO` writes the same bytes beside the song.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `WorkspaceService::snapshotAt` (reads a version and checks its content against its
hash), `revisionMetadata` (author, role, model, operation, parents), `licenceDeclarationsOf` | **Storage**: none added; no schema change |
**Testing**: CTest, Qt-free check program on in-memory workspaces, the export through the command | **Target Platform**: Windows x64 first,
Linux and macOS build | **Project Type**: library and CLI | **Performance Goals**: one read per version; 1000 versions in a few seconds |
**Constraints**: no prompt, transcript, key or local path in the record; exports without the option byte-identical |
**Scale/Scope**: one core file, one command, one export option

## Constitution Check

- I Platforms: plain C++20 with no platform code. PASS.
- II Qt-free core: the rules live in mg_core; no Qt, no network. PASS.
- III/IV Honest evidence: the report says what it measured and what it cannot tell; every criterion has a planted case that must be rejected. PASS.
- Workspace: read-only; one durable song, no schema change, locks and the stale-revision refusal untouched. PASS.
- Offline default: no provider, nothing is sent. PASS.
- Re-check after design: no violation; Complexity Tracking is not needed.

## Project Structure

```text
include/midigenesis/workspace/phrase_lineage.h, src/workspace/phrase_lineage.cpp   # record, verification, JSON
src/cli/studio/studio_song_reports.cpp                                             # studio song lineage
src/cli/studio/studio_album_export.cpp                                             # studio export --phrase
tests/cli/studio/reports/song_reports_check.cpp, tests/cli/studio/reports/reports.cmake  # backlog.mg_3048.*
```

**Structure Decision**: the record is a workspace read model, so it lives beside revision_provenance and history_index.
