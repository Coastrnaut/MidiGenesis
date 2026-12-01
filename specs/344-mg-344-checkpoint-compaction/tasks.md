# Tasks: MG-344 Checkpoint compaction

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/journal-maintenance.md, quickstart.md
**Tests**: required (constitution V). Real validation on other hardware or with power loss is out of scope and not
claimed; evidence is automated on real files with process-level behaviour only.

## Phase 1: Setup

- [X] T001 Register `core.workspace_journal_maintenance_standalone` (tests/core_standalone/workspace_journal_maintenance_check.cpp, mg_core only) in tests/workspace_saving.cmake; register the Qt test tests/workspace_qt/test_workspace_journal.cpp with mg_workspace_qt (RUN_SERIAL: real files and timing)
- [X] T002 Add the port types and two non-pure virtuals with "not supported" defaults to include/midigenesis/workspace/store.h; add include/midigenesis/workspace/journal_maintenance.h with the contract (thresholds 4 MiB / 64 MiB / 256 MiB / 30000 ms; "0 < passive <= truncate <= warn; 1000..3600000") and stubs in src/workspace/journal_maintenance.cpp

## Phase 2: Foundational

- [X] T003 Write the red-phase core check and Qt test; record the failing runs in .autonomy/evidence/MG-344/red-phase*.log

## Phase 3: User Story 1 - bounded journal, history kept (P1)

- [X] T004 [US1] Core tests: decideMaintenance table (unsupported, non-WAL, below passive, passive, truncate, interval not elapsed), validateJournalPolicy bounds (FR-002)
- [X] T005 [US1] Qt test: 300 versions on a real workspace, counts of versions/branches/checkpoints/events and the content hash of every version recorded through an independent connection; passive fold with no readers folds all log frames; truncate fold leaves a 0-byte journal; counts and hashes equal afterwards; journal_size_limit reads back 67108864 (FR-001, FR-006, SC-001)
- [X] T006 [US1] Implement decideMaintenance/validateJournalPolicy in src/workspace/journal_maintenance.cpp and journalStatus/checkpointJournal + journal_size_limit pragma in src/workspace_qt/sqlite_store.cpp

## Phase 4: User Story 2 - readers never block the studio or fake "saved" (P1)

- [X] T007 [US2] Core tests: JournalMaintainer with a scripted fake store whose fold blocks on a latch - run() returns in < 50 ms, a second request while queued returns the same future, busy -> deferred, ws.store.busy error -> deferred, other errors passed through, stop refuses (ws.queue.stopped), a SaveTracker observed before/after is unchanged (FR-003, FR-004, FR-005, SC-002)
- [X] T008 [US2] Qt test: a reader connection holding a snapshot; more versions committed; maintainer on its own connection (busy timeout 50 ms) reports deferred; the reader still sees its old head; a writer commit during maintenance succeeds; after the reader closes the next run completes (US2 AC1-AC3, SC-003)
- [X] T009 [US2] Implement JournalMaintainer (own thread, own store, one queued request) in src/workspace/journal_maintenance.cpp

## Phase 5: User Story 3 - warning when the journal stays large (P2)

- [X] T010 [US3] Tests: journalLarge set when walBytesAfter >= warnAtBytes (core with fake sizes; Qt with a tiny warning size and a held reader) (FR-007, SC-004)
- [X] T011 [US3] Studio wiring in src/gui/document.{h,cpp} and src/gui/mainwindow.cpp: maintainer for a writable attached workspace (second SqliteWorkspaceStore, busy timeout 50 ms, opened on the maintainer thread), requestJournalMaintenance()/journalReport(), 30 s QTimer, status-bar message when journalLarge; fallback and read-only report not applicable; smoke test in tests/gui/test_studio_checkpoint.cpp: the request returns at once and a report arrives (FR-008)

## Phase 6: Polish

- [X] T012 [P] Research note docs/round3/research/mg-344-checkpoint-compaction.md; sources S644 (sqlite3_wal_checkpoint_v2), S645 (PRAGMA journal_size_limit / wal_checkpoint) registered with inventory rows; research checks
- [X] T013 Release build, targeted ctest (journal, sqlite, durability, crash, autosave, checkpoint, studio), Qt-free core build + ctest; logs and README in .autonomy/evidence/MG-344/
- [X] T014 Commit MG-344 scoped

## Dependencies

T001-T003 first; US1 -> US2 (worker uses the port) -> US3; Polish last.

## Parallel opportunities

T012 parallel with implementation.

## Implementation strategy

Port + adapter + policy (US1), worker (US2), studio wiring and warning (US3).
