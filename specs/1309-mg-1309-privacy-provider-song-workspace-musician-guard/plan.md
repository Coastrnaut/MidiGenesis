# Implementation Plan: Warn when a song workspace sits in a synced cloud folder (MG-1309)

**Branch**: `feat/spec-ahead-7` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The synced-folder rule lives today only in the new-song quick start (`src/composer/quickstart.cpp:70-74`
`syncFolderName`, used at :187-191). It moves into the MG-337 durability module as one shared rule. The durability
request gains a `syncFolder` flag, which the SQLite store sets from the database path, the same way it sets
`networkPath` (`src/workspace_qt/sqlite_store.cpp:2023`). `assessDurability` adds the warning `sync_folder` after
`network_location`, so the stored `durability.verified` payload lists it. The quick start keeps its code and message
and calls the shared rule. The studio warning (US2) is a GUI split, MG-1309b.

## Technical Context

**Language**: C++20. mg_core (`src/workspace`, `src/composer`) is Qt-free; `src/workspace_qt` is the SQLite store.
**Code read** (all opened):
- `include/midigenesis/workspace/durability.h:28-57`: `kNetworkLocationWarning`, `DurabilityRequest {readOnly,
  allowRollbackFallback, networkPath}`, `DurabilityReport.warnings`, `isNetworkPath`, `durabilityEventPayload`.
- `src/workspace/durability.cpp:39-67` `assessDurability` (the network warning is pushed first, at :42, before the
  read-only early return, so read-only reports carry warnings too); `:69-74` `isNetworkPath`; `:76-88` the payload
  (`warnings` array in report order; no path).
- `src/workspace_qt/sqlite_store.cpp:2022-2031`: the request is built from the path, and `recordDurability`
  (:1749-1770) appends a record only when the payload differs from the latest one.
- `src/composer/quickstart.cpp:55-68` `components()` (splits on `\` and `/`), `:70-74` `syncFolderName`, `:140-192`
  `checkLocation` (message "'<name>' is a synchronised folder: ...").
- Studio: `src/gui/document.cpp:806` `attachWorkspace`, `:1124` reads `link->store->durability()`;
  `src/gui/notification_area.cpp:17` already includes durability.h; `src/gui/quick_start_wizard.cpp:188` shows the
  quick start warnings. No studio code shows a durability warning today.
- Tests: `tests/core_standalone/workspace_durability_check.cpp` (`core.workspace_durability_standalone`,
  `tests/workspace/CMakeLists.txt:186-190`); `tests/workspace_qt/test_workspace_durability.cpp` (`test_workspace_durability`,
  `tests/qt/CMakeLists.txt:143-144`); `tests/core_standalone/composer_quickstart_check.cpp:150-158` (sync names), registered
  at `tests/composer.cmake:14-16`.
**Constraints**: Qt-free core; text-only check (no probing); payload without path; no metric rows; no network or spend.

## Constitution Check

- Qt-free core: the rule and the report change are in mg_core; only the one-line request change is in the Qt store. PASS.
- Replay: stored events are never rewritten; local songs get byte-identical payloads (the `warnings` array stays empty);
  no musical data is touched. PASS.
- Privacy: the record holds the code only, never the path or folder name (MG-337 payload rule). PASS.
- Offline: no network call; the check reads text. PASS.
- GUI in src/gui is a split: MG-1309b. PASS.

## Project Structure

```text
include/midigenesis/workspace/durability.h   kSyncFolderWarning, DurabilityRequest.syncFolder, syncFolderComponent()
src/workspace/durability.cpp                 rule + warning
src/workspace_qt/sqlite_store.cpp            request.syncFolder from the path (:2023)
src/composer/quickstart.cpp                  syncFolderName replaced by the shared rule (message unchanged)
tests/core_standalone/mg1309_sync_folder_check.cpp       new, Qt-free
tests/workspace_qt/mg1309_sync_folder_record_test.cpp    new, Qt (real store in a temporary "OneDrive" folder)
tests/privacy_provider_r7.cmake                          registrations
```

## Split

- **MG-1309a** (this plan, about 1.5 h): FR-001..005, FR-007.
- **MG-1309b** (GUI, about 1 h): FR-006. After `attachWorkspace` succeeds, when `store->durability().warnings` holds
  `sync_folder`, `StudioDocument` emits one signal and the notification area shows the warning; offscreen test.

## Phases

- Phase 0: [research.md](research.md). Phase 1: [data-model.md](data-model.md),
  [contracts/sync-folder.md](contracts/sync-folder.md), [quickstart.md](quickstart.md).

## Complexity Tracking

None.
