---
description: "Task list for MG-2010 Re-preview waiting work after an equivalent head move"
---

# Tasks: MG-2010 Re-preview waiting work after an equivalent head move (CAP-0435, AC-1)

**Tests**: required by the ledger acceptance.

**Feature CTest regex**: `^backlog\.cap_0435\.ac01_re_preview_safe_work_after_equivalen$|^core\.approval_inbox$`

**Planted faults** (driver only, through a test seam):
- F1 (ledger fault): the driver runs the inbox with the re-preview step skipped (it calls only `buildApprovalInbox`); at least one path must leave the candidate stale with no approvable replacement, and the driver must report that "both paths trigger re-preview" fails.
- F2: a head moved to different content (edit not undone) must give `equivalentHead == false` and no re-preview.
- F3: a second `repreviewEquivalent()` run must add no candidate and no rebase record (store record count unchanged).

## Phase 1: Setup

- [ ] T001 Create tests/core_standalone/repreview_equivalent_check.cpp printing `repreview_equivalent_check: OK`, modelled on tests/core_standalone/approval_inbox_check.cpp (memory store, a session, one Patch candidate waiting on version V, native engine, no provider)
- [ ] T002 Register `backlog.cap_0435.ac01_re_preview_safe_work_after_equivalen` in tests/composer_review.cmake after `core.approval_inbox` (mg_test_program mg_core_tests repreview_equivalent_check, link mg_core, mg_apply_flags, PASS_REGULAR_EXPRESSION "repreview_equivalent_check: OK", TIMEOUT 300)

## Phase 2: Foundational

- [ ] T003 In include/midigenesis/orchestration/approval_inbox.h add `bool equivalentHead = false;` to `InboxItem` ("in memory only; true iff stale and base envelope hash == head envelope hash") and declare `Result<std::vector<ReplacementPreview>> ApprovalInboxActions::repreviewEquivalent();`
- [ ] T004 In src/orchestration/approval_inbox.cpp move the re-check body of `previewReplacement` (after its actor and stale checks: session load, head snapshot, listCandidates, `rebaseCandidate`, the Offered/Refused mapping with the lock reason) into one private helper; `previewReplacement` calls it unchanged (core.approval_inbox and gui.approval_inbox.replacement_preview keep passing)

## Phase 3: User Story 1 - equivalent head re-previewed (P1)

**Goal**: waiting work survives undo and restore back to its base. **Independent test**: the feature test.

- [ ] T005 [US1] In `buildApprovalInbox` (src/orchestration/approval_inbox.cpp, where `it.stale` is set and `baseSnap` is read) set `it.equivalentHead = it.stale && baseSnap.value().revision.envelopeHash == head.value().revision.envelopeHash`; store nothing; `InboxItem::text()` says the song is back to the prepared version instead of the stale refusal sentence when set
- [ ] T006 [US1] Implement `repreviewEquivalent()`: rebuild the inbox; for each Patch item with `equivalentHead && replacedBy.empty()` call the helper of T004 as `TaskActorKind::System`; decide nothing, approve nothing, no provider
- [ ] T007 [US1] Driver path 1: edit the song (new head), `DocumentBridge::undo()` (include/midigenesis/workspace/document_bridge.h, records ChangeKind::Undo), run `repreviewEquivalent`; expect one Offered preview, the replacement's notes byte-identical to the original's, original `replacedBy` set, approval through `ApprovalInboxActions::decide` succeeds and main changes only then
- [ ] T008 [US1] Driver path 2: same with `restoreVersion(bridge, V, reason)` (include/midigenesis/workspace/revision_restore.h, the person's bridge on the session branch); same expectations; then F1-F3 and a read-only store (`MemoryWorkspaceStore::setReadOnly(true)`) giving `recorded == false` and nothing stored

## Phase 4: Polish

- [ ] T009 Run the feature regex through the test token (`ctest --preset agent-ninja-release -R ... -j 8 --timeout 900`)
- [ ] T010 Split MG-2010 part 2 (studio window slot): src/gui/approval_inbox_panel.cpp calls `repreviewEquivalent` after each refresh; proposed in plan.md for the lead to allocate

## Dependencies

T001-T004, then T005-T008. T007 and T008 share one driver file (sequential).

## Implementation Strategy

Single story, about 2 hours, offline.
