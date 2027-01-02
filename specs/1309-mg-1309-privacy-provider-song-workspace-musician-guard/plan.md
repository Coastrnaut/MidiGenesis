# Implementation Plan: Warn when a song workspace sits in a synced cloud folder (MG-1309)

**Branch**: `feat/night-group-3` | **Date**: 2026-12-22, rewritten 2026-12-31 | **Spec**: [spec.md](spec.md)

## Summary

MG-1315 already moved the synced-folder rule into `mg::locationRisk` (include/midigenesis/core/song_location.h), which the new-song quick
start and the studio's notice on opening a song share. What is missing is the song's own record. The durability request gains a
`syncFolder` flag, which the SQLite store sets from the full database path; `assessDurability` adds the warning `sync_folder` after
`network_location`, so the stored `durability.verified` payload lists it.

## Technical Context

**Language**: C++20. mg_core (`src/workspace`, `src/core`) is Qt-free; `src/workspace_qt` is the SQLite store.
**Code read**: `DurabilityRequest`, `assessDurability` (the network warning comes before the read-only return, so read-only reports carry
warnings too), `durabilityEventPayload` (warnings in report order, no path); the store's open, which builds the request from the path as
given, and `recordDurability`, which appends a record only when the payload differs from the latest one; `locationRisk`, which looks for a
synced folder first and for a network share second, so a share inside a synced folder gives both warnings.
**Constraints**: text-only check (no probing); payload without path; no metric rows; no network or spend.

## Constitution Check

- Qt-free core: the report change is in mg_core; only the request is built in the Qt store. PASS.
- Replay: stored events are never rewritten; local songs get byte-identical payloads; no musical data is touched. PASS.
- Privacy: the record holds the code only, never the path or folder name. PASS.
- Offline: no network call; the check reads text. PASS.

## Project Structure

```text
include/midigenesis/workspace/durability.h   kSyncFolderWarning, DurabilityRequest.syncFolder
src/workspace/durability.cpp                 the warning
src/workspace_qt/sqlite_store.cpp            request.syncFolder from the full path
tests/core_standalone/sync_folder_record_check.cpp   new, Qt-free
tests/workspace_qt/test_sync_folder_record.cpp       new, Qt (real store in a temporary "OneDrive" folder)
tests/workspace/CMakeLists.txt, tests/qt/CMakeLists.txt   registrations
```

## Complexity Tracking

None.
