# Tasks: Recovery shows the last approved take and what changed since (MG-3816)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/recovery-take.md, quickstart.md

## Phase 1: Setup

- [x] T001 Register `backlog.cap_0614.ac05_show_last_approved_take_delta_recove` for tests/gui/test_recovery_approved_take.cpp in tests/qt/CMakeLists.txt (offscreen, RESOURCE_LOCK qt-offscreen, TIMEOUT 300)

## Phase 2: Foundational

- [x] T002 Add include/midigenesis/orchestration/recovery_take.h and src/orchestration/recovery_take.cpp: find the newest version with operation `approval` or named by a `promote` decision ("newest first; at most 1000 versions searched"), compare it with the stored version (`diffNotes`, `diffEnvelopes`), reads only (FR-006)
- [x] T003 Add the words of contracts/recovery-take.md to the same files: sentence ("labels are cut after 80 characters") and details ("at most 200 lines, then `... and <k> more changed note(s).`")

## Phase 3: User Story 1 - Judge the recovered song by its music (P1)

**Goal**: FR-001..FR-004, FR-006..FR-008, SC-001..SC-003. **Independent test**: `backlog.cap_0614.ac05_show_last_approved_take_delta_recove`.

- [x] T004 [US1] Write tests/gui/test_recovery_approved_take.cpp, main case: approve a take, edit (add, remove, move and change notes), stop without closing, reopen in the window; the question names version, label and time, the counts equal the test's own count, the details list each changed note; Open read-only leaves the song file byte-identical; Recover puts the sentence in the status line; the buttons are unchanged
- [x] T005 [US1] Compute the take once in src/gui/document.cpp before the recovery decider is asked, only when the scan needs attention; expose text and details in src/gui/document.h and add the sentence to `recoverySummary()`
- [x] T006 [US1] Show the sentence and "Show Details..." in the recovery question in src/gui/mainwindow.cpp; choices, order and default unchanged

## Phase 4: User Story 2 - Honest when there is nothing to compare (P2)

**Goal**: FR-005, FR-008. **Independent test**: the other cases of tests/gui/test_recovery_approved_take.cpp.

- [x] T007 [US2] Extend tests/gui/test_recovery_approved_take.cpp: nothing approved, no change since, only the tempo changed, a take undone later, a promoted candidate, more than 200 changed notes, the words for a take that cannot be read, and a normal close (no text at all)

## Phase 5: Polish

- [X] T008 Build and run the quickstart regex of specs/3816-mg-3816-recovery-last-approved-take/quickstart.md
- [X] T009 Fail check: with the text left out of the question the test fails; record it in specs/3816-mg-3816-recovery-last-approved-take/quickstart.md
- [X] T010 Run the ux checks of `mg_repo_check` and `^governance\.(interface_index|r6_test_honesty)$`; regenerate the tests/resources/generated files they name (2026-12-21: interface_index 0 defects, inventory, catalogue and panel checks pass; r6_test_honesty and ux.capability_map fail only for names already on main: backlog.cap_0039.ac03/ac04 and studioBatchSend/studioBatchCollect)

## Dependencies

T001 -> T002 -> T003 -> T005 -> T006 -> T004 -> T007 -> T008 -> T009 -> T010.

## Parallel example

T004 (test file) can be written while T005 and T006 are written.

## Implementation strategy

MVP is US1; US2 adds only words and test cases.
