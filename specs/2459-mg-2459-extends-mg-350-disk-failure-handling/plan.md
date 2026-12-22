# Implementation Plan: Storage faults during saves (MG-2459, extends MG-350)

**Branch**: `feat/r7-g028-song` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/2459-mg-2459-extends-mg-350-disk-failure-handling/spec.md`

## Summary

Residual of MG-350. The fault classifier and recovery copy (MG-350), save tracker (MG-337), project header (MG-397),
writer queue (MG-324), project lock (MG-325 family) and startup recovery scan (MG-346) exist. One Qt test program proves
AC-1..AC-3 on real SQLite workspace files with the existing fault oracle. One product gap was found while planning: the
header's failure tooltip, the draft-checkpoint failure text and the autosave badge text copy the store error's raw
message, which can carry a file path (for example an engine "unable to open database file" message with the folder).
The fix adds one mg_core helper that returns a person-facing fault text and falls back to the classifier's plain
sentence whenever the raw message holds a path; the three places use it. Messages without a path are unchanged, so
existing pins ("Save failed: ", "Draft checkpoint failed: checkpoint write failed") still hold.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets; GCC/Clang CI)
**Primary Dependencies**: mg_core (disk_fault, durability, autosave, document bridge, checkpoint scheduler, startup
recovery, writer queue, shell project header), mg_workspace_qt (SQLite store, project lock), Qt6::Core (temp folders,
QProcess for the child)
**Storage**: SQLite workspace files in a QTemporaryDir
**Testing**: CTest through `mg_qt_tests`; `backlog.r8_186.ac01`, `backlog.r8_186.ac02`, `backlog.r8_186.ac03`; plus the
existing `shell_header_check`, `workspace_autosave_check`, `workspace_disk_fault_check` and `test_workspace_disk_faults`
**Target Platform**: Windows x64 (record), Linux and macOS CI
**Project Type**: desktop application libraries
**Performance Goals**: each case under 10 s (CTest timeout 300 s)
**Constraints**: offline, no provider, no real disk filled or damaged; Qt offscreen
**Scale/Scope**: one new test source, one helper (header + source in mg_core), three call sites

## Constitution Check

- Qt-free core: the helper lives in mg_core (src/workspace/disk_fault.cpp), standard library only. PASS.
- Single durable Song Workspace Service; atomic commits; stale refusal; lock checks: all saves go through the service,
  tracker and autosave; the tests assert them. PASS.
- Paid work pauses on save failure: asserted (criticalPersistenceAvailable false). PASS.
- Privacy (no raw paths in person-facing text): this feature closes the gap. PASS.
- Offline default: no provider. PASS.
- Goldens, fixtures, schema byte-identical: no change. PASS.

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2459-mg-2459-extends-mg-350-disk-failure-handling/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/fault-text.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/disk_fault.h   # + containsRawPath, personFaultText
src/workspace/disk_fault.cpp                 # implementation
src/shell/project_header.cpp                 # save tooltip and drafts text use personFaultText (shared file, 2 lines)
src/workspace/autosave.cpp                   # badge text uses personFaultText (1 line)
tests/workspace_qt/mg2459_disk_failure.cpp   # cases ac01 ac02 ac03 and the child mode
tests/qt/CMakeLists.txt                      # registration after the MG-2458 block (shared file)
```

**Structure Decision**: same pattern as MG-2457/MG-2458 test programs.

## Design

- **ac01**: seed a song (64 notes) on a SQLite file. Engine disk-full (page limit 0) on an edit: tracker Failed,
  header save == SaveFailed with safeRevision == stored head sequence and retryOffered, criticalPersistenceAvailable
  false, stored head/versions/integrity unchanged (fresh read-only connection). Project lock: the session holds a
  ProjectLock on the song folder; a second tryAcquire on the same folder reports HeldByOther. Writer queue: open a
  WriterQueue on the same file and submit three commit jobs while a statement hook fails the first COMMIT; jobs record
  enter/leave stamps under a mutex: no overlap, submission order, failed job changes nothing, head moves only to
  successful jobs' versions. Lift the limit, retry: Saved with savedRevision = new head, paid work available, versions + 1.
  Export: saveProject of the stored head music to another folder, loadProject equals the edited music.
  Planted control: a tracker fed `committed()` on failure (the MG-350 reverted plant) would show Saved; asserted by the
  header check `save != Saved` and safeRevision == old head.
- **ac02**: failed save of an edit that adds 8 notes; writeRecoveryCopy to another folder; loaded notes equal the
  unsaved music per track (pitch, start, duration, velocity) and differ from the head. Path scrub: for each of the six
  fault kinds, an Error whose message embeds the temp folder path and a file name; classifyStoreFailure message/action
  and personFaultText contain no path; buildProjectHeader with that error in SaveView and in CheckpointView: saveState
  text/tooltip/accessibleName and drafts text contain no path; autosave badge text likewise. Planted control: with the
  raw message copied (MG-350 behaviour) the header tooltip contains the path; the test asserts containsRawPath is true
  on the raw input so the oracle itself is proven.
- **ac03**: parent seeds the song, spawns `mg_qt_tests mg2459_disk_failure child <db>`. The child opens the song, starts
  a CheckpointScheduler, sets the draft of the change (the MGL text of the edit) and writes a stage checkpoint, then
  saves the edit through autosave with a statement hook that, at COMMIT (Before), prints `READY` and blocks. The parent
  kills it (TerminateProcess). Reopen: head == seed head, music reads back equal to the seed, integrity clean;
  scanRecovery condition != Clean, checkpoint present with the draft equal to the child's change text, and that draft
  differs from the head; a fresh SaveTracker view is not Saved. Planted control: a scan that ignores the stage
  checkpoint would return Clean; asserted by condition != Clean.

## Complexity Tracking

None.
