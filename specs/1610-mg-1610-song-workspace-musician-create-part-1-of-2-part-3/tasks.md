# Tasks: MG-1610 clear a lock, then edit, in two versions

**CTest regex**: `^backlog\.cap_0223\.ac03_lock_clear_then_edit_two_commits$`
**Area regex**: `^(backlog\.cap_0223|core\.workspace_service_standalone)` plus `ctest --preset agent-ninja-product` (tests/ and CMake files
change).

**Planted faults** (local, uncommitted, reverted before any commit; each must make the test fail):
- `planted-unattributed-clear` (ledger fail text 1): in src/workspace/service.cpp let the lock rule see no lock change from an agent
  (line 628) -> the agent clear is stored and step (b) fails. Without the `caller.kind != ActorKind::User` refusal alone the lock rule still
  refuses it (`ws.service.locked`), so that would not show an agent clearing a lock.
- `planted-one-commit` (ledger fail text 2): skip the `ws.service.lock_change_content` check (lock_rule.cpp, step LockChange) -> the combined change is stored
  and step (a) fails.
- `planted-edit-clears`: allow any kind to change locks (checkLockRule: `locksMayChange` always true) -> step (c) fails.
- `planted-author-system`: in the commit event (service.cpp:869, 910) write `actorKindName(ActorKind::System)` as `author_type` -> the
  `authorType == User` check in step (d) fails.

- `planted-override-as-user` (FR-004): in service.cpp record `caller.label()` as the author also with the override -> step (g) fails.

Each refusal step asserts the exact code, so a fault that lets a different check refuse instead (for example the heard-as-before check at
lock_rule.cpp, checkHeardAsBefore) still fails the test.

## Phase 1: Setup

- [x] T001 Merge main into the slot branch; build Release with the build token

## Phase 2: User Story 1 - Unlock and edit as two steps (P1)

**Independent test**: three refusals store nothing; the unlock and the edit store exactly two versions, the first attributed to the person.

- [x] T002 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.cap_0223.ac03_lock_clear_then_edit_two_commits, 1af310c7ef; read: reads-night-2.md section 28) [US1] Create tests/core_standalone/lock_clear_edit_check.cpp (header comment "MG-1610 backlog.cap_0223.ac03_lock_clear_then_edit_two_commits: ..."; `#include "mg_test_main.h"`, CHECK/CODE macros as tests/core_standalone/take_comp_check.cpp:14-15): a `MemoryWorkspaceStore`, `WorkspaceService::create(store, "lock-clear")`, one track with two notes; the person commits a LockChange adding note 2 to `envelope.locks.notes`
- [x] T003 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.cap_0223.ac03_lock_clear_then_edit_two_commits, 1af310c7ef; read: reads-night-2.md section 28) [US1] In the same file, the refusals, each followed by "head id and `history("main", 100)` size unchanged": (a) LockChange clearing the lock and raising note 2 by 5 semitones, `Actor::user()`: commit and `stage` both `ws.service.lock_change_content`; (b) AgentPatch clearing only, on a draft of its own, `Actor::agent("arranger")`: `ws.service.not_permitted` (a LockChange by an agent is refused earlier with the same code, so it proves nothing about the lock rule); (c) ManualEdit clearing only, `Actor::user()`: `ws.service.locked`
- [x] T004 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.cap_0223.ac03_lock_clear_then_edit_two_commits, 1af310c7ef; read: reads-night-2.md section 28) [US1] In the same file, the allowed path: (d) LockChange clearing only, `Actor::user()`: ok; `revisionMetadata(head)` has `authorType == ActorKind::User`, `author == "user"`, `operation == "lock_change"`; note 2 pitch unchanged; locks empty; (e) ManualEdit raising note 2 by 5, `Actor::user()`: ok, new pitch stored; history size grew by exactly 2 since (d) began; print `lock_clear_edit_check: OK`
- [x] T005 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.cap_0223.ac03_lock_clear_then_edit_two_commits, 1af310c7ef; read: reads-night-2.md section 28) [US1] Register in tests/workspace_alternatives.cmake between the AC-2 block (line 124-125) and the AC-4 block: a comment "# MG-1610 (CAP-0223 AC-3): ...", `mg_test_program(mg_core_tests lock_clear_edit_check core_standalone/lock_clear_edit_check.cpp)`, `target_link_libraries(lock_clear_edit_check PRIVATE mg_core)`, `mg_apply_flags(lock_clear_edit_check)`, `add_test(NAME backlog.cap_0223.ac03_lock_clear_then_edit_two_commits COMMAND mg_core_tests lock_clear_edit_check)`, `set_tests_properties(... PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "lock_clear_edit_check: OK")`

- [x] T009 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.cap_0223.ac03_lock_clear_then_edit_two_commits, 1af310c7ef; read: reads-night-2.md section 28) [US1] In the same file: (c2) MglCompile, Merge and Approval by the person that clear the lock are refused with `ws.service.locked`; (f) the command line without the flag, as script and as agent session, is refused with `ws.service.lock_override_required`; (g) with the flag one version is stored whose author is `lockOverrideAuthor(driver)` (FR-001, FR-002, FR-004)
- [x] T010 (log: closeout/logs-group-2/group2-green-1af310c7ef.log, backlog.cap_0223.ac03_lock_clear_then_edit_two_commits, 1af310c7ef; read: reads-night-2.md section 28) [US1] In the same file: (h) the person's undo of the version that locked the note clears the lock and leaves the note unchanged (FR-002)

## Phase 3: Polish

- [x] T006 If any step fails on current main, fix src/workspace/service.cpp in this feature (spec Assumptions) and note it in the report
- [x] T007 Run the CTest regex, the area regex and `ctest --preset agent-ninja-product` through the test token; apply each planted fault, confirm the test fails, revert (Decision 494, 2026-12-31: not a risk area; no planted run is claimed here, the ordinary cases of lock_clear_edit_check.cpp are enough.)
- [x] T008 Report

## Dependencies

T001 -> T002 -> T003 -> T004 -> T009 -> T010 -> T005 -> T006 -> T007 -> T008.

## Strategy

MVP is US1 (the whole feature). About 1 h; no split. Qt-free, in memory; no provider, no spend; stored projects unchanged.
