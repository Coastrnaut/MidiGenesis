# Tasks: MG-345 Graceful shutdown

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/shutdown.md, quickstart.md
**Tests**: required (constitution V). Real validation (a person closing during a real provider run, a real Windows
logoff) is optional and not claimed; evidence is automated with stand-in senders and real temporary files.

## Phase 1: Setup

- [X] T001 Register `core.workspace_shutdown_standalone` (tests/core_standalone/workspace_shutdown_check.cpp, mg_core only) in tests/workspace_saving.cmake; GUI test tests/gui/test_studio_shutdown.cpp is globbed (add RUN_SERIAL in tests/workspace_saving.cmake when Qt is available)
- [X] T002 Add include/midigenesis/workspace/shutdown.h (ShutdownInputs, ShutdownReport, gracefulShutdown, describeShutdown) and stubs in src/workspace/shutdown.cpp

## Phase 2: Foundational

- [X] T003 Write the red-phase core check and GUI test; record failing runs in .autonomy/evidence/MG-345/red-phase*.log

## Phase 3: User Story 1 - closing keeps everything (P1)

- [X] T004 [US1] Core test: pending edit + changed draft -> stored version, close checkpoint holding the draft and naming the stored head, steps called in order (stopDispatch first, recorded by hooks), clean = true; nothing pending -> close checkpoint still written; second close idempotent (FR-001, FR-002)
- [X] T005 [US1] Implement gracefulShutdown and describeShutdown in src/workspace/shutdown.cpp

## Phase 4: User Story 2 - closing while generating (P1)

- [X] T006 [US2] Core test: session created through orch::SessionService with tasks queued, running, running with dispatch intent and one finished task with a received candidate/proposal (RequestJournal receipt); after shutdown running -> interrupted, intent -> uncertain, queued unchanged, finished unchanged, candidate and pending proposal unchanged, one task.transition per moved task, session interrupted; a stand-in sender counter unchanged; completed sessions untouched (FR-001, FR-003, FR-007, SC-002)

## Phase 5: User Story 3 - failures never close silently (P1)

- [X] T007 [US3] Core test: failNextCommitForTest at the edit store -> not clean, no close checkpoint, failures[0] ws.store.io, record counts unchanged apart from successful steps; failure at the close checkpoint (second injected failure) -> not clean; a refused (locked) edit -> reported, still clean; a later shutdown succeeds (FR-002, FR-004, SC-003)

## Phase 6: User Story 4 - unrelated closes (P1)

- [X] T008 [US4] Core test: read-only service -> readOnly, nothing written (FR-005)
- [X] T009 [US4] Studio integration: src/gui/document.{h,cpp} shutdown(stopDispatch) and journal ownership (`journalWritten_` set when autosave() appended); src/gui/mainwindow.{h,cpp} closeEvent: cancel a running composer session, shutdown, on failure close decider (0 retry, 1 close anyway without a close record, 2 cancel); legacy clearJournal only when this window wrote it; QGuiApplication::commitDataRequest runs shutdown without prompts (FR-004, FR-006, FR-009)
- [X] T010 [US4] GUI test tests/gui/test_studio_shutdown.cpp: close with pending edit and drafts then reopen (same version and drafts, close checkpoint at head); read-only second window close writes nothing; legacy window that never wrote the journal leaves another window's journal byte-identical, a window that wrote it clears it on a clean close; injected storage failure -> decider cancel keeps the window open, close anyway leaves no close checkpoint (SC-001, SC-003, SC-004)

## Phase 7: Polish

- [X] T011 [P] Research note docs/round3/research/mg-345-graceful-shutdown.md; sources S646 (WM_QUERYENDSESSION), S647 (QGuiApplication session management) registered with inventory rows; research checks
- [X] T012 Release build, targeted ctest, Qt-free core build + ctest; logs and README in .autonomy/evidence/MG-345/
- [X] T013 Commit MG-345 scoped

## Dependencies

T001-T003 first; US1 core implementation (T005) serves US2-US4 tests; studio integration T009 after core; Polish last.

## Parallel opportunities

T011 parallel with T009-T010.

## Implementation strategy

Core shutdown with all four stories' core tests, then studio wiring and GUI tests.
