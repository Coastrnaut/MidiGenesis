# Implementation Plan: MG-350 Disk failure handling

**Branch**: `worktree-agent-a9d39b3f4f9744adb` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free `disk_fault.h`: `classifyStoreFailure(const Error&)` maps `ws.store.disk_full | permission | busy | io |
corrupt` (and `ws.health.*`, `ws.backup.*` causes) to a `DiskFault` with a plain message and action;
`writeRecoveryCopy(folder, composition, now)` writes `<safe title>-recovery-<yyyymmddThhmmssZ>[-n].mgproj` through the
existing project writer, never overwriting (a numbered suffix when the name exists) and refusing the workspace folder
itself; `suggestRecoveryFolder(documentsDir, workspaceDir)` returns `<Documents>/MidiGenesis Recovery` unless that is
inside the workspace folder. The SQLite adapter gains `limitPagesForTest(maxPages)` (engine `max_page_count`) so a
real "database or disk is full" is produced by the engine. The studio adds Edit > Save Recovery Copy...
(`actionSaveRecoveryCopy`), `StudioDocument::saveRecoveryCopy(folder, &path)`, and a save-badge tooltip naming the
reason (from `classifyStoreFailure`) and both actions.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 (studio, SQLite adapter)
**Primary Dependencies**: SaveTracker (MG-337), EditAutosave (MG-342), DocumentBridge, project file writer
(`saveProject`), SqliteWorkspaceStore statement hook (MG-337 test hook)
**Storage**: no migration
**Testing**: `core.workspace_disk_fault_standalone` (classification table; recovery copy: new file, loads equal, second
copy different name, workspace folder refused, unwritable folder → error; memory-store commit failure through
EditAutosave: tracker failed, never saved, head unchanged, paid work paused, retry stores once);
`test_workspace_disk_faults` (Qt, real SQLite: disk full via max_page_count, locked via a second connection holding
`BEGIN IMMEDIATE` with a 200 ms busy timeout, permission via the file read-only attribute, I/O error via the statement
hook at COMMIT (simulated); each: typed error, tracker failed, head/versions/events unchanged, integrity clean, reopen
equals; recovery copy equals the unsaved music); `test_studio_disk_fault` (Qt Widgets: Save Recovery Copy action exists
and writes a loadable copy; save badge tooltip names the reason after a locked-file failure)
**Constraints**: no automatic retry; nothing overwritten; no paths in badge text

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Qt-free, offline core | Pass |
| III Modular | Pass: test hook isolated to the adapter |
| IV Bounded input | Pass |
| V Test-first | Pass |
| VI Honest evidence | Pass: simulated I/O error labelled; real faults for full / locked / permission |
| VII Privacy | Pass |
| Studio 2.0 durability | Pass: failed saves sticky, paid work paused |

Post-design re-check: pass.

## Interfaces

See [contracts/disk-fault.md](contracts/disk-fault.md) and [data-model.md](data-model.md).
