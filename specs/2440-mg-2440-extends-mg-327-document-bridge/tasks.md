# Tasks: MG-2440 stale gesture reapply and discarded redo (extends MG-327)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/stale-reapply.md
**Tests**: requested (AC-1 backlog.r8_167.ac01, AC-2 backlog.r8_167.ac02)

## Phase 1: Setup

- [X] T001 Declare InterveningVersion, InterveningChange, ReapplyOutcome, interveningChange, reapplyPreview and reapplyGesture in include/midigenesis/workspace/stale_reapply.h (per data-model.md; Qt-free)

## Phase 2: Foundational

- [X] T002 Implement interveningChange in src/workspace/stale_reapply.cpp: history(branch, kMaxHistoryLimit), stop at base.revision, reverse to oldest first, kind from revisionMetadata operation, author and scope from the record; `ws.reapply.base` when the walk ends below 1000 without the base; `truncated` when 1000 read

## Phase 3: User Story 1 - see what changed (P1)

**Independent test**: base, two writes by another writer, list from the base.

- [X] T003 [US1] Write the listing part of tests/core_standalone/gesture_reapply_check.cpp (two versions listed in order with kind and author; empty at head; foreign base refused `ws.reapply.base`)

## Phase 4: User Story 2 - reapply (P1)

**Independent test**: disjoint change stored once with both changes; same-note change refused, nothing stored.

- [X] T004 [US2] Implement reapplyPreview and reapplyGesture in src/workspace/stale_reapply.cpp (refresh, mergeEnvelopes with the base envelope + edited score as incoming, whole-song scope; clean -> bridge.edit(score, "reapply: <label>"); clashes -> `ws.reapply.conflicts` naming `kind:identity (reason)`; nothing to reapply -> `ws.bridge.noop`)
- [X] T005 [US2] Add the reapply cases to tests/core_standalone/gesture_reapply_check.cpp: clean (1 version, kind manual_edit, label, both changes), clash (0 versions, head and undo state unchanged, preview lists the clash and 2 intervening versions), locked clash, nothing to reapply, read-only, and a head moved by another writer between preview and store (the preview stores nothing; the reapply then merges onto the newest head; a store refused as stale stays the bridge's own check); with an attached plan the stored version has the plan detached
- [X] T006 [US2] Planted fault for AC-1 in the same file: run the assertions against a stand-in with MG-327's passed behaviour (gesture dropped, empty listing) and require them to fail; print `backlog.r8_167.ac01: OK (... planted refused)`

## Phase 5: User Story 3 - discarded redo reachable (P2)

- [X] T007 [US3] AC-2 part in tests/core_standalone/gesture_reapply_check.cpp: edit A, edit B, undo, edit C; B opens by id with B's exact score, canRedo false, B in history, verifyGraph(true) no defect; planted: the same reachability check on an id the store never held must fail; print `backlog.r8_167.ac02: OK (...)`

## Phase 6: Polish

- [X] T008 Register backlog.r8_167.ac01 and ac02 in tests/workspace_bridges.cmake (mg_test_program in mg_core_tests, PASS_REGULAR_EXPRESSION on the OK line); add honesty-reasons entries if the test-honesty check asks; add core-step rows only if the gate core filter drops them
- [X] T009 Build mg_core_tests through the build token and run `^backlog\.r8_167\.ac0[12]$|^core\.workspace_document_bridge_standalone$|^governance\.(interface_index|r6_test_honesty|gate_core_step_dropped_list)$` through the test token; `git diff --stat` shows no document_bridge, studio or golden file

## Dependencies

T001 -> T002 -> T003; T002 -> T004 -> T005 -> T006; T001 -> T007 (independent of US1/US2); all -> T008 -> T009.
Parallel: T007 can be written beside T003-T006 (same file, so in sequence in practice).

## Strategy

MVP: US1 + US2 (AC-1). US3 (AC-2) is a test addition.

## Implementation notes (2026-12-22)

- T005: the "head moves" case is checked as preview, another write, then reapply (two intervening versions, both
  changes kept); a stale refusal between the merge and the store cannot happen in one thread and is the bridge's own
  `ws.service.stale` check (MG-327). The plan case: an attached plan at the base ends detached and kept as a reference.
- T008: test-honesty needed no new reason (governance.r6_test_honesty passed); the gate core filter keeps both tests
  (governance.gate_core_step_dropped_list passed), so no row was added.
- T009: ac01 "8 groups; planted MG-327 behaviour refused in 8 of 8 groups" (after T010; about 2 s); ac02 "2 planted refused"; 8/8 targeted
  tests passed. `git diff --stat` adds stale_reapply.h/.cpp, gesture_reapply_check.cpp and 11 lines of
  tests/workspace_bridges.cmake; no document_bridge, studio or golden file.

## Phase 7: Convergence

- [X] T010 Add a check that more than 1000 versions after the base give `truncated` with 1000 listed versions, and that the reapply still stores on the head, in tests/core_standalone/gesture_reapply_check.cpp per FR-001 (partial)

## Phase 8: Convergence

- [ ] T011 Reach interveningChange, reapplyPreview and reapplyGesture from a product entry point (the studio piano-roll stale-gesture notice with Reapply, or a CLI/MCP command) with a registered tier_gate test that drives that entry point, or bind the proposed split id named in spec Scope and record it in the ledger notes, per FR-001/FR-002/FR-003/FR-004 (partial)

## Gate 4c review (2026-12-25)

- T011 stays open: interveningChange, reapplyPreview and reapplyGesture have no product entry point; the alternative (bind the split id in the ledger notes) is the lead's ledger step.
