# Tasks: Approval inbox offers a replacement preview for a stale candidate (MG-1454)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/replacement-preview.md, quickstart.md
**Tests**: requested by the acceptance (`gui.approval_inbox.replacement_preview`).

## Phase 1: Setup

- [ ] T001 Declare `rebasedPairs(ws::WorkspaceStore&, const ws::TaskId&)` in include/midigenesis/orchestration/conflict_resolution.h and implement it beside `supersededRecords` in src/orchestration/conflict_resolution.cpp ((original, replacement) of every `candidate.rebased` record, oldest first)

## Phase 2: Foundational

- [ ] T002 Add `replacedBy` and `replaces` to `InboxItem` in include/midigenesis/orchestration/approval_inbox.h; fill them in `buildApprovalInbox` from `rebasedPairs` and append "replaced by <12>" / "replaces <12>" to `InboxItem::text()` in src/orchestration/approval_inbox.cpp
- [ ] T003 Declare `ReplacementPreview` (kind offered|refused, original, replacement, checkedRevision, reasons, recorded, text()) and `ApprovalInboxActions::previewReplacement(const InboxItem&, const TaskActor&)` in include/midigenesis/orchestration/approval_inbox.h

## Phase 3: User Story 1 - carry a disjoint candidate onto the new version (P1)

**Independent test**: approve one of two disjoint candidates, preview the other, approve the replacement, both changes in the song.

- [ ] T004 [US1] Add slot `replacementPreview` to tests/gui/test_approval_inbox_panel.cpp: two disjoint candidates, approve one in the panel, Alt+P on the stale other, the status names the replacement, the original row still says stale and "replaced by", the replacement row says "replaces", asking again returns the same replacement and stores nothing new, approving the replacement gives a song with both changes
- [ ] T005 [US1] Register `gui.approval_inbox.replacement_preview` (mg_studio_tests test_approval_inbox_panel replacementPreview, RESOURCE_LOCK qt-offscreen, TIMEOUT 300, offscreen environment) in tests/qt/CMakeLists.txt
- [ ] T006 [US1] Implement `previewReplacement` in src/orchestration/approval_inbox.cpp (person only `orch.inbox.not_permitted`; patch and stale only `orch.inbox.not_stale`; re-read, gone `orch.inbox.gone`; `rebaseCandidate` with reads {} and the task's IngestScope on the session branch head) and `ReplacementPreview::text()`
- [ ] T007 [US1] Add the "Preview replacement (Alt+P)" button `approvalInboxReplace`, `previewReplacementSelected()`, enabling only for a selected stale patch, status text and replacement selection in src/gui/approval_inbox_panel.h and src/gui/approval_inbox_panel.cpp

## Phase 4: User Story 2 - refuse a re-preview that would collide (P1)

- [ ] T008 [US2] Extend slot `replacementPreview` in tests/gui/test_approval_inbox_panel.cpp: an overlapping sibling is refused with a reason naming the overlap and no new candidate; a sibling whose track is locked after it was prepared is refused with a reason containing "lock"; the originals stay listed as stale; a plan item and an agent actor are refused

## Phase 5: Polish

- [ ] T009 Build `mg_studio_tests` and `mg_core_tests`, run `gui.approval_inbox.replacement_preview`, `core.approval_inbox`, `test_approval_inbox_panel` and the conflict-resolution tests offscreen through the test token (quickstart.md)

## Dependencies

T001 -> T002 -> T003 -> T006 -> T007; T004/T005 written before T006; T008 after T007; T009 last.

## Parallel examples

T004 and T005 touch different files.

## Implementation strategy

MVP is US1 (T001-T007); US2 adds refusal cases to the same slot.
