# Tasks: MG-324 Single writer queue

**Input**: specs/324-mg-324-single-writer-queue/ (plan, spec, data-model, contracts/writer-queue.md)
**Tests**: required (constitution V), written first.

## Phase 1: Setup

- [X] T001 Confirm MG-322 service/store and MG-323 SQLite store are on the branch; mg_core globs src/workspace/*.cpp

## Phase 2: Foundational (tests first)

- [X] T002 Declare WriterQueueOptions ("maxQueued 1..65536, default 1024"), StoreFactory, WriterQueue, ReaderService and openReader in include/midigenesis/workspace/writer_queue.h
- [X] T003 [P] Write tests/core_standalone/workspace_writer_check.cpp: concurrent clients (4 x 25 commits with stale retry) + 4 readers over the in-memory store; gap-free ordered chain; non-decreasing reader sequences; all jobs on the writer thread in FIFO order; submission latency under a 300 ms job; heartbeat gap; queue full; stop/drain/stopped; exception; factory failure
- [X] T004 [P] Write tests/workspace_qt/test_workspace_writer.cpp: same concurrency over SqliteWorkspaceStore (writer-thread store, per-thread reader stores), reopen verifies the chain, and a writer-store use from a client thread is refused (ws.store.thread)
- [X] T005 Register core.workspace_writer_standalone and test_workspace_writer in tests/CMakeLists.txt; record red phase .autonomy/evidence/MG-324/red-phase-build.log

## Phase 3: User Story 1 - one ordered history (P1)

- [X] T006 [US1] Implement start (writer thread runs factory + WorkspaceService::open, start() waits for the outcome), the FIFO job loop and convenience submissions in src/workspace/writer_queue.cpp

## Phase 4: User Story 2 - non-blocking submission (P1)

- [X] T007 [US2] Make submit O(1) under the queue mutex (no waiting on execution), bounded with immediate ws.queue.full

## Phase 5: User Story 3 - ownership and shutdown (P2)

- [X] T008 [US3] Implement stop/drain/join (idempotent, destructor), ws.queue.stopped, ws.queue.exception capture, counters, writerThread(), and destruction of store and service on the writer thread; implement openReader

## Phase 6: Polish

- [X] T009 Write docs/round3/research/mg-324-single-writer-queue.md (S470, S473)
- [X] T010 Build Release -j 16, targeted ctest, core-only build and ctest; logs to .autonomy/evidence/MG-324/
- [X] T011 Commit MG-324 scoped (no ledger edits)

## Dependencies

T001 -> T002 -> T003/T004 [P] -> T005 (red) -> T006 -> T007 -> T008 -> T009 -> T010 -> T011.

## Implementation strategy

MVP = US1 + US2 in one source file; US3 completes lifecycle handling.
