# Tasks: The caller that has waited longest gets the next build token (MG-4906)

**Input**: Design documents from `specs/4906-mg-4906-token-queue/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/waiting-line.md

**State**: The code is written (a74aec519e, repaired up to 206f9ed506). Every box stays open until an outside judge has compared it with the code, or a named
log shows it.

**Targeted tests**: `^governance\.build_token`

## Phase 1: Setup

- [x] T001 Read the header of cmake/build_token.cmake and the existing cases in tests/governance/build_token_test.cmake; the exit codes and the number of tokens stay as they are (ticked 2026-12-26: confirmed by the outside closeout read of 2026-12-26, section B (own reading of cmake/build_token.cmake and the 14 cases, both unchanged since), with the integration check t4.log at ebd9634e53: line 74 "Test #2696: governance.build_token_queue ... Passed 183.40 sec"; lines 29, 31, 33: governance.build_token, _pools, _reserve "Passed"; governance.build_token_queue is full scope and did not run in gate 8)

## Phase 2: Foundational

- [x] T002 Add the ticket and its name `<pool>-<SLOTS>-<GATE_SLOTS>_<start>_<sign of life>_<w|l>_<folder key>_<id>.ticket` in `<token folder>/queue/`: write, rename, read and count; a failed rename leaves the ticket and its place, in cmake/build_token.cmake (FR-001, FR-008; data-model.md) (ticked 2026-12-26: confirmed by the outside closeout read of 2026-12-26, section B (own reading of cmake/build_token.cmake and the 14 cases, both unchanged since), with the integration check t4.log at ebd9634e53: line 74 "Test #2696: governance.build_token_queue ... Passed 183.40 sec"; lines 29, 31, 33: governance.build_token, _pools, _reserve "Passed"; governance.build_token_queue is full scope and did not run in gate 8)

## Phase 3: User Story 1 - Served in the order of arrival (P1)

**Goal**: a later caller never takes a shared token while an earlier one waits.

**Independent Test**: case 1 of tests/governance/build_token_queue_test.cmake

- [x] T003 [US1] Take a ticket when no token is found, and renew it at every look (15 s) in cmake/build_token.cmake (FR-001) (ticked 2026-12-26: confirmed by the outside closeout read of 2026-12-26, section B (own reading of cmake/build_token.cmake and the 14 cases, both unchanged since), with the integration check t4.log at ebd9634e53: line 74 "Test #2696: governance.build_token_queue ... Passed 183.40 sec"; lines 29, 31, 33: governance.build_token, _pools, _reserve "Passed"; governance.build_token_queue is full scope and did not run in gate 8)
- [x] T004 [US1] Try no shared token while the count of earlier callers is above 0; name the count in the message; exit code 2 without waiting; a caller without a ticket (an older copy) is not counted, in cmake/build_token.cmake (FR-002, FR-010) (ticked 2026-12-26: confirmed by the outside closeout read of 2026-12-26, section B (own reading of cmake/build_token.cmake and the 14 cases, both unchanged since), with the integration check t4.log at ebd9634e53: line 74 "Test #2696: governance.build_token_queue ... Passed 183.40 sec"; lines 29, 31, 33: governance.build_token, _pools, _reserve "Passed"; governance.build_token_queue is full scope and did not run in gate 8)
- [x] T005 [US1] Take a free token at once when nobody waits, and delete the own ticket when a token is taken, in cmake/build_token.cmake (FR-003) (ticked 2026-12-26: confirmed by the outside closeout read of 2026-12-26, section B (own reading of cmake/build_token.cmake and the 14 cases, both unchanged since), with the integration check t4.log at ebd9634e53: line 74 "Test #2696: governance.build_token_queue ... Passed 183.40 sec"; lines 29, 31, 33: governance.build_token, _pools, _reserve "Passed"; governance.build_token_queue is full scope and did not run in gate 8)
- [x] T006 [US1] Cases earlier_caller_first, killed_caller_skipped and ticket_renewed in tests/governance/build_token_queue_test.cmake (FR-001, FR-002, FR-004) (ticked 2026-12-26: confirmed by the outside closeout read of 2026-12-26, section B (own reading of cmake/build_token.cmake and the 14 cases, both unchanged since), with the integration check t4.log at ebd9634e53: line 74 "Test #2696: governance.build_token_queue ... Passed 183.40 sec"; lines 29, 31, 33: governance.build_token, _pools, _reserve "Passed"; governance.build_token_queue is full scope and did not run in gate 8)

## Phase 4: User Story 3 - The line never holds the work up (P1)

**Goal**: a killed caller, a damaged entry or an unusable folder stops nobody.

**Independent Test**: cases 2, 3, 6, 7, 8, 9, 13 and 14 of the same file

- [x] T007 [US3] Don't count a waiting ticket older than 120 s; delete any ticket older than 10 minutes, in cmake/build_token.cmake (FR-004, FR-006) (ticked 2026-12-26: confirmed by the outside closeout read of 2026-12-26, section B (own reading of cmake/build_token.cmake and the 14 cases, both unchanged since), with the integration check t4.log at ebd9634e53: line 74 "Test #2696: governance.build_token_queue ... Passed 183.40 sec"; lines 29, 31, 33: governance.build_token, _pools, _reserve "Passed"; governance.build_token_queue is full scope and did not run in gate 8)
- [x] T008 [US3] Skip a file whose name is no ticket name and name it once in the output; go on without the line only when no ticket can be written, with one `no-queue` line with the reason in waits.log; the time limit holds, in cmake/build_token.cmake (FR-008, FR-009) (ticked 2026-12-26: confirmed by the outside closeout read of 2026-12-26, section B (own reading of cmake/build_token.cmake and the 14 cases, both unchanged since), with the integration check t4.log at ebd9634e53: line 74 "Test #2696: governance.build_token_queue ... Passed 183.40 sec"; lines 29, 31, 33: governance.build_token, _pools, _reserve "Passed"; governance.build_token_queue is full scope and did not run in gate 8)
- [x] T009 [US3] Leave the reserved token outside the line in cmake/build_token.cmake (FR-007) (ticked 2026-12-26: confirmed by the outside closeout read of 2026-12-26, section B (own reading of cmake/build_token.cmake and the 14 cases, both unchanged since), with the integration check t4.log at ebd9634e53: line 74 "Test #2696: governance.build_token_queue ... Passed 183.40 sec"; lines 29, 31, 33: governance.build_token, _pools, _reserve "Passed"; governance.build_token_queue is full scope and did not run in gate 8)
- [x] T010 [US3] Cases others_do_not_block, old_ticket_deleted, reserved_token_exempt, unknown_name_skipped, no_queue_folder, ticket_open_elsewhere and older_copy_beside in tests/governance/build_token_queue_test.cmake (FR-002, FR-004 to FR-010) (ticked 2026-12-26: confirmed by the outside closeout read of 2026-12-26, section B (own reading of cmake/build_token.cmake and the 14 cases, both unchanged since), with the integration check t4.log at ebd9634e53: line 74 "Test #2696: governance.build_token_queue ... Passed 183.40 sec"; lines 29, 31, 33: governance.build_token, _pools, _reserve "Passed"; governance.build_token_queue is full scope and did not run in gate 8)

## Phase 5: User Story 2 - A place is not lost by giving up (P2)

**Goal**: the same folder gets its old place back within 10 minutes.

**Independent Test**: cases 4, 5, 11 and 12 of the same file

- [x] T011 [US2] Mark the ticket as left at exit code 2 and 3; take the oldest left or dead ticket of the same folder and line back at the next call, in cmake/build_token.cmake (FR-005) (ticked 2026-12-26: confirmed by the outside closeout read of 2026-12-26, section B (own reading of cmake/build_token.cmake and the 14 cases, both unchanged since), with the integration check t4.log at ebd9634e53: line 74 "Test #2696: governance.build_token_queue ... Passed 183.40 sec"; lines 29, 31, 33: governance.build_token, _pools, _reserve "Passed"; governance.build_token_queue is full scope and did not run in gate 8)
- [x] T012 [US2] Hold a lock on `queue/<id>.lock` from before the first waiting ticket until the caller ends; at the first look of a call, test the lock of its folder's waiting tickets in a child process and take the place when it is free; delete the lock file with its ticket, in cmake/build_token.cmake (FR-005; data-model.md, Lock file) (ticked 2026-12-26: confirmed by the outside closeout read of 2026-12-26, section B (own reading of cmake/build_token.cmake and the 14 cases, both unchanged since), with the integration check t4.log at ebd9634e53: line 74 "Test #2696: governance.build_token_queue ... Passed 183.40 sec"; lines 29, 31, 33: governance.build_token, _pools, _reserve "Passed"; governance.build_token_queue is full scope and did not run in gate 8)
- [x] T013 [US2] Cases place_kept, place_kept_after_timeout, place_kept_after_kill and killed_without_lock_file in tests/governance/build_token_queue_test.cmake (FR-004, FR-005) (ticked 2026-12-26: confirmed by the outside closeout read of 2026-12-26, section B (own reading of cmake/build_token.cmake and the 14 cases, both unchanged since), with the integration check t4.log at ebd9634e53: line 74 "Test #2696: governance.build_token_queue ... Passed 183.40 sec"; lines 29, 31, 33: governance.build_token, _pools, _reserve "Passed"; governance.build_token_queue is full scope and did not run in gate 8)

## Phase 6: Polish

- [x] T014 Register governance.build_token_queue (900 s) in tests/governance/CMakeLists.txt, scope full in tests/gate_scope.cmake, and its entry in tests/governance/dispositions.json (ticked 2026-12-26: tests/governance/CMakeLists.txt:910-914, tests/gate_scope.cmake:72, tests/governance/dispositions.json:157; confirmed by the outside closeout read of 2026-12-26, section B)
- [x] T015 Run `ctest -R "^governance\.build_token"` through the test token: the new test and the three existing ones pass (FR-003, FR-011, SC-005); name the log (ticked 2026-12-26 from the log: integration check t4.log at ebd9634e53, lines 29, 31, 33 and 74: governance.build_token, governance.build_token_pools, governance.build_token_reserve and governance.build_token_queue "Passed"; confirmed by the outside closeout read of 2026-12-26, section B)
- [ ] T016 Show the five faults of quickstart.md red through CTest; name the logs
- [x] T017 Renew tests/test-audit.tsv (one new row) in a last commit of its own (ticked 2026-12-26: the row is tests/test-audit.tsv:5648; confirmed by the outside closeout read of 2026-12-26, section B)
- [ ] T018 After the roll-out, look through waits.log of one evening for a caller that a later one passed (SC-004); record the result

## Requirement and case

| Requirement | Shown by |
|---|---|
| FR-001 | cases 9 and 10 |
| FR-002 | cases 1 and 2 |
| FR-003 | the existing cases of governance.build_token |
| FR-004 | cases 2, 9 and 12 |
| FR-005 | cases 2, 4 and 5; after a kill cases 11 and 12 |
| FR-006 | case 3 |
| FR-007 | case 6 |
| FR-008 | cases 7 and 8; case 13 for a failed rename (on Windows; elsewhere an open file can be renamed) |
| FR-009 | case 8 |
| FR-010 | case 14, with this copy and its line switched off in place of the older one; also tried once by hand with a real older copy |
| FR-011 | the existing cases of governance.build_token, _pools and _reserve |

Without a case: a clock that jumps by more than 10 minutes. A test can't set the computer's clock; case 3 shows the deletion by age.

## Dependencies

T001 → T002 → US1 (T003 to T006) → US3 (T007 to T010) and US2 (T011 to T013) → T014 → T015, T016 → T017 → join → T018. US2 and US3
don't need each other, but all edit the same two files, so no task is marked [P].

## Strategy

US1 alone gives the order, but isn't safe to use without US3. US1 and US3 together are the smallest useful part.
