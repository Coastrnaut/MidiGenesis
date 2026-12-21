# Tasks: Every version listed after reopen (MG-2255, AC-1)

**Input**: plan.md, spec.md, data-model.md, contracts/history-list.md, quickstart.md

## Phase 1: Setup

- [ ] T001 Confirm no workspace schema change (data-model.md: "No stored data changes") in include/midigenesis/workspace/service.h

## Phase 2: Foundational (service read)

- [ ] T002 Add `historyFrom(branch, from, limit)` to include/midigenesis/workspace/service.h and src/workspace/service.cpp: "limit 1..1000 (else `ws.service.limit`)", `from` "must be a version on the branch's first-parent line (else `ws.service.revision`)", newest first

## Phase 3: User Story 1 - every version listed after reopen (P1)

**Goal**: FR-001..FR-004. **Independent test**: `backlog.cap_0614.ac01_show_revision_across_reopen`.

- [ ] T003 [US1] Change `historyEntries(int limit = 0)` in src/gui/document.h and src/gui/document.cpp: 0 = every version, paged 1,000 at a time through `history`/`historyFrom`; n >= 1 = newest min(n, 1000)
- [ ] T004 [P] [US1] Write tests/gui/test_history_reopen.cpp: 1,005 versions, close, reopen, all listed with strictly decreasing numbers; restore the oldest gives 1,006 with the restored content on top and the earlier 1,005 unchanged; 3-version workspace lists 3; `historyEntries(1)` gives 1; `historyFrom` refuses limit 0 and an unknown version
- [ ] T005 [US1] Register `backlog.cap_0614.ac01_show_revision_across_reopen` in tests/qt/CMakeLists.txt (offscreen, RESOURCE_LOCK qt-offscreen, TIMEOUT 300)

## Phase 4: Polish

- [ ] T006 Build the test and run the quickstart regex plus `test_develop_idea_task_path` and `test_studio_storage` (existing callers)
- [ ] T007 Run `^governance\.(interface_index|r6_test_honesty|gate_core_step_dropped_list)$`; add rows only if they report the new test

## Dependencies

T001 -> T002 -> T003 -> T005 -> T006 -> T007; T004 in parallel with T003.

## Implementation strategy

One story (MVP = US1). AC-2..AC-5 are the proposed split, not tasks here.

## Phase 5: Convergence

- [ ] T008 Compare the whole restored song with the oldest version (the empty start has no part to index) per FR-004 (partial)
