# Tasks: MG-405 Multiple windows/monitors

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/aux-windows-contract.md](contracts/aux-windows-contract.md), [data-model.md](data-model.md)
**Tests**: required (constitution V, test-first). Red phase recorded before implementation.

## Phase 1: Setup

- [X] T001 Register `core.shell_aux_windows` in tests/shell.cmake and `test_aux_windows` RUN_SERIAL

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write tests/core_standalone/shell_aux_windows_check.cpp (registry: lowest free slot, "at most 2 per kind", `shell.aux.limit`, `shell.aux.unknown`; placement table of at least 8 layouts; keys `shell/aux/<kind>/<slot>` unique; static_assert limit)
- [X] T003 [P] Write tests/gui/test_aux_windows.cpp (edit in an auxiliary roll is one undo step visible in the main window; analysis follows the revision; close during playback keeps transport state, revision, undo and save state; 10 open/edit/close cycles; limit message; views detached; windows close with the main window; read-only workspace refuses edits)
- [X] T004 Declare include/midigenesis/shell/aux_windows.h with stub src/shell/aux_windows.cpp and src/gui/aux_window.{h,cpp} skeleton; record the failing run in .autonomy/evidence/MG-405/red-phase.log

## Phase 3: User Story 1 - editor on a second monitor (P1)

- [X] T005 [US1] Implement src/shell/aux_windows.cpp (registry, placement)
- [X] T006 [US1] Implement src/gui/aux_window.{h,cpp} editor kind and StudioShell commands `actionOpenEditorWindow` / `actionOpenAnalysisWindow` with View menu actions and limit handling in src/gui/studio_shell.{h,cpp}

## Phase 4: User Story 2 - analysis window (P2)

- [X] T007 [US2] Analysis kind of AuxWindow reading every published revision

## Phase 5: User Story 3 - placement (P3)

- [X] T008 [US3] Save geometry on close (`shell/aux/<kind>/<slot>`), restore through placeOnScreens with the screens' available geometry

## Phase 6: Polish

- [X] T009 [P] keyboard.md rows; capability-map rows; docs/round3/ux/multiple-windows.md; inventory if changed
- [X] T010 [P] Research note docs/round3/research/mg-405-multiple-windows.md; sources S766, S767; research checks
- [X] T011 Release build, targeted ctest (shell, roll, keyboard, focus); Qt-free core build + core ctest; logs in .autonomy/evidence/MG-405/

## Dependencies

T001 -> T002-T004 (red) -> US1 (T005-T006) -> US2 (T007) -> US3 (T008) -> Polish.

## Implementation strategy

MVP = US1 (editor window that never loses work when closed).

## Phase 7: Convergence

- [X] T012 Assert in tests/gui/test_aux_windows.cpp that a running background job stays running and the save state (dirty flag) is unchanged across every auxiliary window close per FR-003 (partial)
