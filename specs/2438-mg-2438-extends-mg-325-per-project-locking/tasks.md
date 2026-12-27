# Tasks: Per-project locking, follow-up (MG-2438, extends MG-325)

**Input**: specs/2438-mg-2438-extends-mg-325-per-project-locking/ (spec, plan, research, data-model, contracts/lock-follow-tests.md, quickstart)

**Tests**: requested (SC-001..SC-004). Feature test regex: `^backlog\.r8_165\.` (also rerun `^test_workspace_lock$` unchanged)

**Splits**: **MG-2438-gui** (AC-2: studio window read-only title and status text, reopen as writable after the first window closes, and the window's follow of the writer through `StudioDocument::followCommittedHead`; studio window slot). No task here touches src/gui.

## Phase 1: Setup

- [ ] T001 Read include/midigenesis/workspace_qt/project_lock.h, src/workspace_qt/project_lock.cpp (description write at offset 0, lock byte at 2^40 ~141/~171, share-write open ~240, messages ~100-137), tests/workspace_qt/test_workspace_lock.cpp (startHolder, edit helper) and tests/tools/workspace_lock_holder.cpp

## Phase 2: Foundational

- [ ] T002 Add the stdin command `commit <pitch>` to tests/tools/workspace_lock_holder.cpp: open `WorkspaceService` on its store, take `snapshot("main")`, add one note of that pitch at tick 0 of track 0 (adding a track when the song has none), commit as the user, print `committed <sequence>` and flush; print `commit-failed <code>` on an error; update the header comment
- [ ] T003 Create tests/workspace_qt/test_lock_follow.cpp (QtTest, QTemporaryDir, the same `startHolder` pattern as test_workspace_lock.cpp, holder path from MG_LOCK_HOLDER / MG_LOCK_HOLDER_PROGRAM) with helpers `sendCommit(holder, pitch) -> sequence` and `rewriteDescription(dir, pid, "released")` (opens workspace.lock with QFile ReadWrite, writes a valid `mg.workspace.lock/1` JSON body at offset 0 and pads the rest of the old body with spaces)

## Phase 3: User Story 1 - the read-only opener follows the writer (P1)

**Independent test**: `backlog.r8_165.ac01_follower_sees_writer_versions`.

- [ ] T004 [US1] Slot `followerSeesWriterVersions` in tests/workspace_qt/test_lock_follow.cpp: holder started; `openWorkspaceDirectory` is read-only; read `snapshot("main")` (sequence s); `sendCommit(holder, 72)` returns s+1; a new `snapshot("main")` has sequence s+1 and a note of pitch 72 at tick 0 of track 0; commit from the opener fails with `ws.service.read_only`; holder released and exits 0
- [ ] T005 [US1] Slot `plantedStaleFollowerRejected`: a test-local `CachedView` that keeps its first Snapshot and returns it for every read; the oracle "opener's read sequence == holder's printed sequence" fails for CachedView and passes for the real service after the same commit
- [ ] T006 [US1] If T004 fails because the read-only service returns the old head, fix the store's read path (each read in its own read transaction) in src/workspace/ or src/workspace_qt/ and rerun `^test_workspace_lock$`; otherwise change no product code

## Phase 4: User Story 2 - stale "released" description, live holder (P1)

**Independent test**: `backlog.r8_165.ac03_stale_released_live_holder`.

- [ ] T007 [US2] Slot `staleReleasedLiveHolder`: holder started; `rewriteDescription(dir, holder pid, "released")`; `openWorkspaceDirectory` is read-only with `diagnosis.status == HeldByOther` and `holder->released == true`; `tryUpgrade` returns false and stays read-only; `probeLock` has `held == true`; the message contains the holder pid and "open in another MidiGenesis session" and contains neither "released" nor "free"; then the body is replaced with unreadable bytes and the same three checks hold with `descriptionReadable == false`
- [ ] T008 [US2] Slot `plantedTrustingAcquireRejected`: a test-local `trustingAcquire(dir)` that reads the body and reports "acquired" when the state is "released"; with the stale body and the live holder it reports acquired, and the live-holder oracle (read-only, takeover refused, probe held) marks it rejected; the real path passes the oracle
- [ ] T009 [US2] If T007 finds the message calling the live lock free or released, fix the HeldByOther text in src/workspace_qt/project_lock.cpp (~100, ~132) without changing the lock rule; otherwise change no product code

## Phase 5: Registration and polish

- [ ] T010 Register in tests/qt/CMakeLists.txt beside `test_workspace_lock` (~204-210): `mg_add_qtest(mg_qt_tests test_lock_follow workspace_qt/test_lock_follow.cpp)`, link mg_workspace_qt, the same MG_LOCK_HOLDER definitions and dependency on workspace_lock_holder; add `backlog.r8_165.ac01_follower_sees_writer_versions`, `backlog.r8_165.ac01_planted_stale_follower_rejected`, `backlog.r8_165.ac03_stale_released_live_holder`, `backlog.r8_165.ac03_planted_trusting_acquire_rejected` each as `COMMAND mg_qt_tests test_lock_follow <slot>` with the qtest ENVIRONMENT (offscreen, PATH, QT_PLUGIN_PATH), TIMEOUT 120 and RUN_SERIAL (they start a holder process)
- [ ] T011 Re-configure (new test source), build `mg_qt_tests` and `workspace_lock_holder` through the build token; run `ctest -R "^backlog\.r8_165\.|^test_workspace_lock$"`; check the Linux/macOS (POSIX lock) path builds

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011. US2 (T007-T009) needs only T003.

## Parallel opportunities

T004-T006 and T007-T009 are slots in the same file; written in order.

## Implementation strategy

MVP: T002-T005 (follow proven), then the stale-description case and its planted copy. AC-2 is MG-2438-gui.
