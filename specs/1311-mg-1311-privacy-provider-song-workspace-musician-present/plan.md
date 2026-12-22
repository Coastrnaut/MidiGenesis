# Implementation Plan: Show what an offline continuation kept and what an erase left behind (MG-1311)

**Branch**: `feat/spec-ahead-7` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Two independent parts, proposed as splits.

- **MG-1311a (AC-1)**: `orch::continuationMarks(service, task)` is a new Qt-free, read-only view.
  - It reads the task's assignment history (`AssignmentService::history`, task_assignment.h:77) for a version whose
    reason is `"resume: continue offline"` (resume_routing.cpp:107).
  - If it finds one, it marks every candidate from `listCandidates` (candidate_store.h:106) by its recorded
    `CandidateProvenance.providerProfile` (candidate_store.h:36-43): not `"offline"` → kept, `"offline"` → new.
  - An unreadable record → origin unknown.
- **MG-1311b (AC-2)**: `composer::erasePrompt` (prompt_history.cpp:121-136) gains a step before
  `tx->erasePrompt` (:130), in the same write transaction:
  1. Scan the text of every checkpoint draft for the entry's description.
  2. Append one `composer.prompt_erased` event (`WorkspaceStore::appendEvent`, store.h:461) whose payload is
     `{seq, drafts:[{checkpoint, at, reason}]}`, with no words.
  3. Return the list beside the notice.

  `composer::erasedDraftHolders(service, seq)` reads that event later. It needs a reader for all checkpoints, which
  does not exist today (only `latestCheckpoint`, store.h:377), so the plan adds `StoreReader::checkpoints()` (all
  rows, oldest first).
- **MG-1311c/d (GUI)**: the marks shown in the work and take list, and the list shown in `PromptHistoryPanel`.

## Technical Context

**Language**: C++20, mg_core (orchestration, composer, workspace) Qt-free, plus the SQLite store in workspace_qt.

**Code read**:
- `include/midigenesis/orchestration/offline_fallback.h:1-40` (MG-462, `chooseOffline` reassigns through
  `ResumeRouter::switchProvider`).
- `src/orchestration/resume_routing.cpp:107` (reason text).
- `include/midigenesis/orchestration/task_assignment.h:50-99` (`AssignmentRecord {version, assignment, actor,
  reason, at}`).
- `include/midigenesis/orchestration/candidate_store.h:36-43,106`.
- `src/orchestration/candidates/candidate_store.cpp:174-200` (the provenance is parsed; malformed →
  `cand.record`).
- `src/composer/prompt_history.cpp:121-136`.
- `include/midigenesis/workspace/store.h:83-91` (CheckpointRecord.draftHash), `:377` latestCheckpoint, `:380`
  blobs(), `:461` appendEvent.
- `include/midigenesis/workspace/plan_bridge.h:63-83` (drafts bundle JSON).
- GUI: `src/gui/prompt_history_panel.cpp:39-74`, `src/gui/offline_fallback_panel.h`.

**Constraints**: read-only views; the erase list is stored in the same transaction; no words in the record; no
provider calls; no schema change (an event, not a column).

## Constitution Check

- Qt-free core: the views and the erase step are in mg_core. The only store change is a new reader
  (`checkpoints()`) in the SQLite store. PASS.
- Replay: old songs have no `composer.prompt_erased` event and show no list. Old candidates are marked from their
  stored provenance. No old record is rewritten. PASS.
- Privacy: the record holds ids, times and reasons only. Scanning happens in memory inside the erase transaction.
  PASS.
- No silent fallback: views only. Continuing offline is still the person's MG-462 choice. PASS.
- GUI split: MG-1311c and MG-1311d. PASS.

## Project Structure

```text
include/midigenesis/orchestration/continuation_marks.h, src/orchestration/continuation_marks.cpp   (1311a)
include/midigenesis/composer/prompt_history.h, src/composer/prompt_history.cpp                      (1311b)
include/midigenesis/workspace/store.h, src/workspace_qt/sqlite_store.cpp (+ in-memory store)        (1311b: checkpoints())
tests/core_standalone/mg1311_continuation_marks_check.cpp                                           (1311a)
tests/workspace_qt/mg1311_erased_draft_list_test.cpp                                               (1311b)
tests/privacy_provider_r7.cmake                                                                     registrations
```

## Splits

| Split | Scope | Estimate |
|---|---|---|
| MG-1311a | FR-001, FR-002, FR-006 | 1.5 h |
| MG-1311b | FR-003, FR-004 core, FR-005 | 2 h |
| MG-1311c | GUI marks | 1 h |
| MG-1311d | GUI list | 1 h |

## Phases

[research.md](research.md), [data-model.md](data-model.md), [contracts/marks-and-list.md](contracts/marks-and-list.md),
[quickstart.md](quickstart.md).
