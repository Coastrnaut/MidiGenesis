# Tasks: Song edits go on when the worker process is unavailable (MG-1741)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/worker-unavailable.md](contracts/worker-unavailable.md)
**Tests**: requested by the ledger (`backlog.cap_0272.ac01_edit_without_worker`).

## Phase 1: Setup

- [X] T001 Register `test_edit_without_worker` (gui loop picks it up) and add `backlog.cap_0272.ac01_edit_without_worker` with RESOURCE_LOCK qt-offscreen in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Add the worker state to ExtensionHost: keep a stopped entry, `workerStopped(id)`, `startProblem(id)` (last enable failure), `endWorker(id)` (ends the process, keeps it enabled), and refuse `generate` with `extension.worker_unavailable` without sending, in include/midigenesis/qt/extensions.h and src/qt/extensions.cpp

## Phase 3: User Story 1 - Keep editing when the worker is gone (P1)

**Independent test**: `backlog.cap_0272.ac01_edit_without_worker`.

- [X] T003 [US1] Write tests/gui/test_edit_without_worker.cpp: real sample extension enabled then its worker ended; score edits apply and undo; Tools menu remark and status tip name the reason; using the command is refused with the reason and leaves the score unchanged; Extensions window row says unavailable; a second running extension stays usable; a could-not-start extension shows its reason; enabling again clears the remark (scenarios 1-5, edge cases)
- [X] T004 [US1] In src/gui/mainwindow.cpp: `generateFromExtension` refuses a stopped extension with `extension.worker_unavailable`; the Tools menu `aboutToShow` sets the command text " - unavailable" plus status and tool tip, and restores them; the action reports the reason when only stopped extensions exist
- [X] T005 [P] [US1] In src/gui/panels.cpp: the Extensions window status column shows "unavailable: its worker process stopped; enable it again" and "disabled (could not start: <reason>)"

## Phase 4: Polish

- [X] T006 Regenerate the UX inventory if it drifts and run ux.*, governance.ia_catalogue, governance.interface_index and governance.r6_test_honesty
- [X] T007 Run the planted fail checks of quickstart.md and record the result there

## Dependencies

T001, T002 → T003 → T004, T005 (different files, [P] between them) → T006, T007.

## Implementation strategy

One story; MVP is the whole feature.
