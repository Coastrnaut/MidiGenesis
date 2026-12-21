# Implementation Plan: Which build made this, and where does a replay first differ

**Branch**: `feat/g-build-prov` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

The configure-time build header gains the exact Qt, Python, CMake and Windows SDK versions; `thisToolchain()` gives them
with a list of missing values. Each version's commit record and each audit row keep a copy. `studio song replay` replays a
branch and names the first difference. Export settings gain the toolchain and how the song was made, and
`midigenesis reproduce` checks the bundle's file hashes first.

## Technical Context

**Language/Version**: C++20, CMake 3.25

**Primary Dependencies**: none new

**Storage**: the song workspace (existing event records, no new column), export JSON files

**Testing**: CTest, songs in memory and one SQLite reopen test; no provider

**Target Platform**: Windows x64, Linux x64, macOS arm64

**Project Type**: library with command line tools

**Performance Goals**: one replay per planned version; no other new cost

**Constraints**: `mg_core` free of Qt; `--version --json` unchanged; the audit hash chain unchanged

**Scale/Scope**: at most 10 000 versions per call

## Constitution Check

- Core free of Qt: the Qt version is text from CMake, no Qt call. Pass.
- Single song workspace: the added data is written in the same transaction as the version or audit row. Pass.
- Privacy: versions and a commit only; no path, user or host. Pass.
- Offline default: no network. Pass.
- Honest evidence: missing values are named; the report says what it does not establish. Pass.

Checked again after the design: no violation.

## Project Structure

```text
cmake/MidiGenesisBuildProvenance.cmake                      versions into the generated header
include/midigenesis/core/build_provenance.h, src/core/...   Toolchain, thisToolchain, JSON both ways
src/workspace/service.cpp, include/.../service.h            "build" in the commit record, RevisionMetadata::build
src/workspace/provider_audit.cpp, include/.../provider_audit.h  the build event of an audit row
include/midigenesis/workspace/history_replay.h, src/workspace/history_replay.cpp   the replay of a history
include/midigenesis/mgl/replay.h, src/mgl/replay.cpp        stored compile switches; first differing event
src/cli/studio/studio_song_replay.cpp                       `studio song replay`
src/cli_ws/ws_cli.cpp                                       audit builds in `validate`
src/export/package.cpp, src/cli/main.cpp                    toolchain, creation, checked replay from a folder
src/cli/studio/studio_album_export.cpp                      served model into the package
tools/evidence/kit/run/run.cpp                              toolchain in the run record
tests/cli/studio/reports/song_replay_check.cpp and others   see tasks.md
```

**Structure Decision**: existing files where the data is already handled; one new workspace unit and one command file.

## Complexity Tracking

None.
