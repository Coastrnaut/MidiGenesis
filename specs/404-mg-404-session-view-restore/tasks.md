# Tasks: MG-404 Session view restore

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/view-session-contract.md](contracts/view-session-contract.md), [data-model.md](data-model.md)
**Tests**: required (constitution V, test-first). Red phase recorded before implementation.

## Phase 1: Setup

- [X] T001 Register `core.shell_view_session` in tests/shell.cmake and `test_session_view_restore` RUN_SERIAL

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write tests/core_standalone/shell_view_session_check.cpp (codec example and 200 random views; at least 12 damaged texts; "at most 256 hidden ids"; reconcile; service on the memory store: per-branch scope, limits "scope 1..64 bytes, key 1..128, value <= 4096 bytes", read-only refusal `ws.service.read_only`, 50 saves without a head, max-sequence or event change)
- [X] T003 [P] Write tests/gui/test_session_view_restore.cpp (on-disk workspace: set workspace, level, zoom, scroll, hidden and active tracks, inspector; close; reopen -> restored; revision token and history length unchanged; .mgproj file view per file, untitled none; damaged stored value ignored; read-only second window never writes; missing tracks dropped)
- [X] T004 Declare include/midigenesis/shell/view_session.h, the store/service methods (include/midigenesis/workspace/{store,service}.h) with stub implementations; record the failing run in .autonomy/evidence/MG-404/red-phase.log

## Phase 3: User Story 1 - reopen where I left it (P1)

- [X] T005 [US1] Implement src/shell/view_session.cpp
- [X] T006 [US1] Implement view preferences in src/workspace/store.cpp (memory), src/workspace_qt/sqlite_store.cpp (SELECT; UPSERT on (scope, key)) and src/workspace/service.cpp (limits, read-only, one transaction, no revision or event)
- [X] T007 [US1] `StudioDocument::projectOpened` in src/gui/document.{h,cpp}; StudioShell capture/apply/restore/save (1 s debounce, close) in src/gui/studio_shell.{h,cpp}; MainWindow close flush in src/gui/mainwindow.cpp

## Phase 4: User Story 2 - per branch (P2)

- [X] T008 [US2] Scope `branch:<id>` from the bridge's branch; per-branch separation covered by T002

## Phase 5: User Story 3 - song files (P3)

- [X] T009 [US3] Legacy file views in QSettings `viewSession/<first 16 hex of SHA-256 of the absolute path>` in src/gui/studio_shell.cpp

## Phase 6: Polish

- [X] T010 [P] docs/round3/ux/session-view-restore.md; capability rows if new named objects; keyboard map unchanged
- [X] T011 [P] Research note docs/round3/research/mg-404-session-view-restore.md; sources S764, S765; research checks
- [X] T012 Release build, targeted ctest incl. workspace and shell suites; Qt-free core build + core ctest; logs in .autonomy/evidence/MG-404/

## Dependencies

T001 -> T002-T004 (red) -> US1 (T005-T007) -> US2 (T008) -> US3 (T009) -> Polish.

## Implementation strategy

MVP = US1 in a song workspace. US2 is the scope rule; US3 adds file projects.

## Phase 7: Convergence

- [X] T013 Store the open song's view before another .mgproj file is opened (pending debounced changes were dropped) in src/gui/mainwindow.cpp, and cover it in tests/gui/test_session_view_restore.cpp per spec Clarifications "saved ... when another project is opened" (partial)
