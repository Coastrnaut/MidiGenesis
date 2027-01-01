# Tasks: Workspace service API residual checks (MG-2435)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/test-contract.md

**Test regex**: `^backlog\.r8_162\.` (new) plus the reruns `^core\.workspace_service_standalone$`, `^core\.shell_presentation$`, `^test_workspace_sqlite$`

**Split**: none (the studio path is checked at the calls StudioDocument forwards to; no src/gui change).

**Rule**: test first. A check that fails on current code is a finding: fix it with the smallest change in the named product file, and note the finding and the fix in this file and in the commit. Gated tests (workspace_service_check.cpp, shell_presentation_check.cpp, test_workspace_sqlite.cpp) are not edited.

## Phase 1: Setup

- [ ] T001 Read include/midigenesis/workspace/service.h (commit, commitSequence, restore, createBranch*, checkpoint), tests/core_standalone/workspace_service_check.cpp (~93-180, 286-344), include/midigenesis/shell/commands.h and tests/core_standalone/shell_presentation_check.cpp (~190-220), tests/cli/studio/reports/reports_common.h, stale_parts_check.cpp and studio_proposal_records.h, src/workspace_qt/sqlite_store.cpp (~55-65)

## Phase 2: Foundational

- [ ] T002 Create tests/core_standalone/workspace_service_residual_check.cpp with modes `restore` and `refusals` (Qt-free, MemoryWorkspaceStore) and register `backlog.r8_162.ac01_checkpoint_restore` and `backlog.r8_162.ac02_stale_locks_immutable` in tests/workspace/CMakeLists.txt after core.workspace_service_standalone, linking mg_core only, PASS_REGULAR_EXPRESSION "workspace_service_residual_check: OK <mode>"

## Phase 3: User Story 1 - Restore, parity, opening (P1)

- [ ] T003 [US1] Mode `restore`: commit c1, checkpoint (Manual, no draft), commit c2 and c3, restore the record's revision (ChangeKind::Restore): head score bytes equal c1's, history grows by one, a second restore at the head is accepted as one more version with the same content (ruling 608); `/tmp` row: `mg::platform::noFollowOpenPath("/tmp/x", link)` gives "/private/tmp/x" on macOS and the input unchanged elsewhere, link empty (FR-001, FR-004)
- [ ] T004 [P] [US1] Create tests/cli/studio/reports/workspace_parity_check.cpp mode `parity`: three equal `Song`s with the same recorded proposal; A `studio proposals accept ID --base HEAD`; B `ws::stagePromotion` + `ws::commitPromotion`; C `orch::previewSelection` over every bar + `orch::acceptSelection`; A, B and C heads have equal score bytes, A and B equal revision kind (FR-002)
- [ ] T005 [US1] Register `mg_reports_program(workspace_parity_check)` and `mg_reports_test(backlog.r8_162.ac01_cli_studio_parity workspace_parity_check parity)` in tests/cli/studio/reports/reports.cmake
- [ ] T006 [P] [US1] Create tests/qt/workspace_copy_path_check.cpp (QtTest, temp folders): create, commit, close; copy the folder; the copy opens with the same workspace id and head; commit to the copy leaves the original's head unchanged, and commit to the original leaves the copy unchanged; open via a relative path and via a trailing separator: same id and head; directory symlink row: ws.store.permission naming the link, or QSKIP-style printed note when links cannot be created (FR-003, FR-004)
- [ ] T007 [US1] Register `mg_add_backlog_qtest(backlog.r8_162.ac01_copied_folder_and_path workspace_copy_path_check qt/workspace_copy_path_check.cpp)` in tests/qt/CMakeLists.txt, linking mg_workspace_qt (pass is the QtTest exit code)

## Phase 4: User Story 2 - Exact refusals (P1)

- [ ] T008 [US2] Mode `refusals`, stale: a token one revision behind gives exactly ws.service.stale on commit and on stage (FR-005)
- [ ] T009 [US2] Mode `refusals`, locks: lock one note; commit, commitSequence (second request touches the lock; whole sequence refused) and restore to a revision where the locked note differs each give exactly ws.service.locked with head and graph record count unchanged; createBranch, createBranchFromVersion and checkpoint succeed (FR-006)
- [ ] T010 [US2] Mode `refusals`, immutable: keep a snapshot, then commit through the cli, gui and mcp bindings of workspace/commands.h; the kept snapshot's score bytes, token and revision id are unchanged (FR-007; the spec's "tool server" adapter is the mcp binding)

## Phase 5: User Story 3 - Dispatcher order (P2)

- [ ] T011 [US3] Create tests/core_standalone/shell_refusal_order_check.cpp: for the 10 pairs of {unknown, disabled, no_song, read_only, stale} plus all five, from all five CommandSource values, the code is the earliest in that order and a handler counter stays 0; prints "shell_refusal_order_check: OK" (FR-008)
- [ ] T012 [US3] In tests/shell.cmake after core.shell_presentation: `mg_test_program(mg_core_tests shell_refusal_order_check core_standalone/shell_refusal_order_check.cpp)`, link mg_core only, and add_test `backlog.r8_162.ac03_dispatcher_refusal_order` with PASS_REGULAR_EXPRESSION "shell_refusal_order_check: OK"

## Phase 6: Polish

- [ ] T013 Re-configure; build through the build token; run `^backlog\.r8_162\.` and the three reruns (Qt with QT_QPA_PLATFORM=offscreen); record any finding and its fix here (FR-009: no schema or stored field change)

## Dependencies

T001 → T002 → (T003, T008-T010); T004 → T005; T006 → T007; T011 → T012; all → T013. T004, T006, T011 can run in parallel after T001.
