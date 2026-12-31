# Implementation Plan: Workspace recovery report (MG-3054)

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free reader `ws::recoveryReport(WorkspaceService&, const RecoveryScan&, const RecoveryReportInput&)` in a new
include/midigenesis/workspace/recovery_report.h and src/workspace/recovery_report.cpp. It reads the newest version of the branch again
(`service.history(branch id, 1)`) and compares its id with the scan's head, then reads that version again
(`service.snapshotAt`) and compares its `envelopeHash` with the stored one and with the scan's content. It fills the branch name, head id,
sequence and `createdAt`, what is kept beside the song (draft keys, task ids, decisions, proposals, unsaved edits given by the caller, unreadable
sessions), and the scan's condition and reasons. `RecoveryScan` gets the field `unreadableSessions`. `recoveryReportText` and `recoveryReportJson`
("mg.ws.recovery_report/1") render it. A `checkRecoveryReport(report, service, scan)` oracle recomputes both checks and fails
on a report whose claimed match differs. Recover and the GUI are unchanged; the window part needs its own MG id.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: `RecoveryScan`, `scanRecovery`, `recoverSession` (startup_recovery.h); `envelopeHash` (envelope.h); `WorkspaceService::branches`, `Snapshot`, `CheckpointInfo` (service.h); `BranchRecord`, `RevisionRecord` (store.h); `Json` (core)

**Storage**: none added (reads only)

**Testing**: CTest; new program `recovery_report_check` (tests/core_standalone/recovery_report_check.cpp) registered in tests/workspace_saving.cmake beside `workspace_recovery_core_check`

**Target Platform**: Windows x64 record; Linux and macOS build

**Project Type**: mg_core library

**Performance Goals**: one history row, one version read and two envelope encodes per report

**Constraints**: Qt-free, no provider, no network, no writes; what scan and recover answer today is unchanged

**Scale/Scope**: one header and source, one test program

## Constitution Check

- I/II: mg_core, no Qt, no network; deterministic. PASS.
- III: no provider object taken, nothing sent (FR-004). PASS.
- V/VI: planted mismatches and a planted false claim rejected. PASS.
- Studio 2.0: reads the single workspace service; no competing score; replay unchanged. PASS.

Re-check after design: PASS.

## Project Structure

```text
include/midigenesis/workspace/recovery_report.h
src/workspace/recovery_report.cpp                 # mg_core glob (re-configure)
tests/core_standalone/recovery_report_check.cpp
tests/workspace_saving.cmake                      # backlog.mg_3054.* registration
```

## Splits

- The window part (FR-006, last sentences) needs an MG id of its own, after MG-4667; src/gui/document.cpp `recoverySummary` and `attachImpl`. The kept edits come from `keptEdits_` there (`keptEditNames`).

## Complexity Tracking

None.
