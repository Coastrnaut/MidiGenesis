# Implementation Plan: Song import keeps the source track of every part (MG-2177)

**Branch**: `feat/g-workspace` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

Record the 0-based SMF track index on every composition track that `smfToComposition` creates (`Track::sourceTrack`,
default -1), save it in the song JSON as `"source_track"` only when set, list it in `ImportReport::sourceTracks`, and make
the inspector's `note.hanging` restrict its match to parts of the warning's SMF track and name that track (number and
name). All in the Qt-free core.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: none new; mg_core only (Qt-free)
**Storage**: the song JSON document (`src/core/score.cpp` to/from JSON); no workspace schema change (schema stays as on main)
**Testing**: CTest; new mode `source_track` of the existing `inspector_findings_check` program (mg_core_tests), test
`backlog.cap_0541.ac01_import_map_names_source_track`
**Target Platform**: Windows x64 (record), Linux and macOS dev
**Project Type**: desktop app + CLI; core library change
**Performance Goals**: no measurable change (one int per track)
**Constraints**: songs without import keep their bytes; old projects load; Qt-free core
**Scale/Scope**: about 5 source files, 1 test file, 1 cmake file, 1 dropped-list row

## Constitution Check

- I Native toolchains: unchanged. PASS
- II Local-first, deterministic core: pure data, mg_core only, no Qt. PASS
- IV Verified MIDI correctness: import output gains one field; notes, ticks and channels are unchanged; tested by
  save/load round trip. PASS
- V Proportionate verification: one targeted test plus the existing inspector and import tests. PASS
- VII Provenance: improves provenance of imported parts. PASS
- Studio 2.0 durable composition: no second store; the field lives in the song document the workspace already keeps. PASS

## Project Structure

### Documentation (this feature)

```text
specs/2177-mg-2177-song-import-system-persist/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/song-source-track.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/core/score.h      Track::sourceTrack
src/core/score.cpp                    "source_track" to/from JSON (only when set; range 0..65535)
include/midigenesis/midi/smf.h        ImportReport::SourceTrack entries + sourceTracks
src/midi/smf.cpp                      set sourceTrack and the report map
src/shell/inspector.cpp               note.hanging restricted match and source track naming
src/workspace/version_diff.cpp        sourceTrack joins the "source" difference
src/workspace/chart_refresh.cpp       sourceTrack joins the "source route changed" check
tests/core_standalone/inspector_findings_check.cpp   mode source_track
tests/inspector_findings.cmake        backlog.cap_0541.ac01_import_map_names_source_track
tests/governance/gate_core_step/core-step-dropped-tests.tsv   one row
```

**Structure Decision**: extend existing modules; no new library or file besides the spec folder.

## Complexity Tracking

None.
