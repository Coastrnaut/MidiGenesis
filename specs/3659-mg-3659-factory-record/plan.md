# Implementation Plan: Song factory per-song record (MG-3659)

**Branch**: `feat/mg-3653-factory-core` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

This feature adds a Qt-free record module in the core (`mg::factory`):

- a write-once header (`mg.factory.song/1`, written atomically);
- an append-only event log (`mg.factory.event/1`, one JSON line per event, hash-chained and flushed on append);
- state derivation;
- a checker, which reports chain, mismatch, unrecorded, secret and study problems with codes.

The `midigenesis factory record init|event|check|show` commands expose the module.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**:
- `core/json.h`;
- `core/project.h` (sha256Hex);
- `midi/smf.h` (writeFileAtomic);
- std::filesystem.

**Storage**: one folder per song: record.json, events.jsonl and the song's files
**Testing**: `core.factory_record`, `cli.factory_record`
**Target Platform**: Windows x64 (record), Linux and macOS (development)
**Constraints**:
- Qt-free;
- no network;
- appends go through std::ofstream in append mode with flush;
- folder paths are relative only;
- std::stable_sort.

**Scale/Scope**: about 600 lines in the core, 150 in the CLI, 2 tests

## Constitution Check

| Principle | Status |
|-----------|--------|
| Qt-free core | Pass |
| Offline default; no credentials | Pass: key by label only; secret scan on write and check |
| Persist before send; no auto-resend (Round 3) | Pass: the header and send event come before the call; an open send derives `uncertain` |
| Raw transcripts out of the portable archive | Pass: only hashes are in the record; raw files stay in the song folder |
| Spec Kit | Pass |

## Project Structure

```text
include/midigenesis/orchestration/factory_record.h  # new
src/orchestration/factory_record.cpp                # new
src/cli/factory_cli.cpp                             # record init|event|check|show
tests/core/test_factory_record.cpp                  # new: core.factory_record
tests/core/CMakeLists.txt                           # register
tests/cli/factory_record.cmake                      # new: cli.factory_record
tests/cli/CMakeLists.txt                            # register
docs/cli/README.md                                  # record paragraph
```

## Complexity Tracking

None.
