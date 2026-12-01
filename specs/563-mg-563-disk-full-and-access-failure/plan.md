# Implementation Plan: MG-563 Disk full and access failure

**Branch**: `worktree-agent-aa2e56c0cdd6ee34e` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A fault-injection campaign over the real autosave path (DocumentBridge + MG-342 EditAutosave + MG-337 SaveTracker +
MG-343 CheckpointScheduler) on real SQLite song files, with an independent read-only oracle after every step. One defect
is expected from code reading and is repaired test-first: when a save reports an error after its COMMIT already ran (an
uncertain outcome), the bridge keeps the old head, the next retry is refused as stale, the pending copy is discarded and
the failure stays sticky forever (never a false "saved", but the music shown can never be confirmed and paid work stays
paused). Fix in `EditAutosave::flush`: on a stale refusal, refresh the bridge; when the refreshed head's music equals
the pending music (canonical JSON), the earlier save is confirmed: `SaveTracker::committed(headToken)`, outcome
Committed with `FlushResult::confirmed = true`, no new version. A Qt-free memory-store hook
`MemoryWorkspaceStore::reportNextCommitFailedForTest()` (publishes, then reports ws.store.io) lets the core-only preset
prove the same rule.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Core/Sql for the real-file test only
**Primary Dependencies**: EditAutosave, SaveTracker, saveBadge, CheckpointScheduler, classifyStoreFailure,
writeRecoveryCopy (MG-350), exportArchive / inspectArchive (MG-353), SqliteWorkspaceStore statement hook and
`limitPagesForTest` (MG-337/350), Win32 security API (advapi32) in the test only
**Storage**: no schema change, no migration
**Testing**:
- `core.fault_autosave_uncertain_standalone` (Qt-free, memory store): a commit published but reported failed; retry
  confirms (saved, same head, versions +1 only once); a different head content still follows the stale rule.
- `test_fault_disk_access` (QtTest, real SQLite, RUN_SERIAL): (1) injection matrix: codes disk_full, io, permission,
  busy x every statement index of one autosave transaction x phases Before/After, invariant "never false saved" by
  oracle, retry -> saved exactly once, integrity clean; (2) quota: engine page limit a few pages above the current size,
  growing edits until the engine refuses, every step checked; (3) lock held by a real child process
  (`fault_lock_holder`, BEGIN IMMEDIATE) while autosave fails busy and an archive export still succeeds; (4) permission:
  read-only attribute, explicit deny-write ACE on the file, deny-create ACE on the folder (journal cannot be created),
  each refusal typed and nothing written, ACL always restored; (5) checkpoint scheduler failures under the hook: draft
  kept, failure sticky, paid work paused, indicator never saved; (6) recover/export offered for every kind: message and
  action path-free, retryOffered, recovery copy loads equal, exported archive verifies and holds the last saved head.
**Target Platform**: Windows x64 (ACL test is Windows-only by construction)
**Constraints**: never fill the real disk; ACL edits only in a QTemporaryDir; no network; no window
**Scale/Scope**: matrix ~ 4 codes x N statements (about 10-20) x 2 phases on a small song

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass (MSVC, CMake, Qt 6) |
| II Qt-free offline core | Pass: autosave fix and memory hook in mg_core, no Qt/network |
| III Modular | Pass: test hooks only; child tool under tests/tools |
| IV Verified correctness | Pass: independent read-only oracle connection |
| V Test-first | Pass: red logs before the fix (core check + matrix) |
| VI Honest claims | Pass: real vs simulated labelled; no hardware fault claimed |
| VII Privacy | Pass: messages path-free; no secrets |
| Studio 2.0 durability | Pass: "saved" only after durable commit; sticky failures pause paid work |

## Project Structure

```text
include/midigenesis/workspace/autosave.h     FlushResult::confirmed
src/workspace/autosave.cpp                   stale-after-failure confirmation
include/midigenesis/workspace/store.h        MemoryWorkspaceStore::reportNextCommitFailedForTest
src/workspace/store.cpp
tests/core_standalone/fault_autosave_uncertain_check.cpp
tests/workspace_qt/test_fault_disk_access.cpp
tests/tools/fault_lock_holder.cpp
tests/fault_storage.cmake                    (new, included from tests/CMakeLists.txt)
docs/round3/research/mg-563-disk-full-and-access-failure.md
```

## Complexity Tracking

None.
