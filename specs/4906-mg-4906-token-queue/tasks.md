# Tasks: The caller that has waited longest gets the next build token (MG-4906)

**Input**: Design documents from `specs/4906-mg-4906-token-queue/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/waiting-line.md

**State**: The code is written (a74aec519e). Every box stays open until an outside judge has compared it with the code, or a named
log shows it.

**Targeted tests**: `^governance\.build_token`

## Phase 1: Setup

- [ ] T001 Read the header of cmake/build_token.cmake and the existing cases in tests/governance/build_token_test.cmake; the exit codes and the number of tokens stay as they are

## Phase 2: Foundational

- [ ] T002 Add the ticket and its name `<pool>-<SLOTS>-<GATE_SLOTS>_<start>_<sign of life>_<w|l>_<folder key>_<id>.ticket` in `<token folder>/queue/`: write, rename, read and count, in cmake/build_token.cmake (FR-001; data-model.md)

## Phase 3: User Story 1 - Served in the order of arrival (P1)

**Goal**: a later caller never takes a shared token while an earlier one waits.

**Independent Test**: case 1 of tests/governance/build_token_queue_test.cmake

- [ ] T003 [US1] Take a ticket when no token is found, and renew it at every look (15 s) in cmake/build_token.cmake (FR-001)
- [ ] T004 [US1] Try no shared token while the count of earlier callers is above 0; name the count in the message; exit code 2 without waiting; a caller without a ticket (an older copy) is not counted, in cmake/build_token.cmake (FR-002, FR-010)
- [ ] T005 [US1] Take a free token at once when nobody waits, and delete the own ticket when a token is taken, in cmake/build_token.cmake (FR-003)
- [ ] T006 [US1] Cases earlier_caller_first, killed_caller_skipped and ticket_renewed in tests/governance/build_token_queue_test.cmake (FR-001, FR-002, FR-004)

## Phase 4: User Story 3 - The line never holds the work up (P1)

**Goal**: a killed caller, a damaged entry or an unusable folder stops nobody.

**Independent Test**: cases 2, 3, 6, 7, 8 and 9 of the same file

- [ ] T007 [US3] Don't count a waiting ticket older than 120 s; delete any ticket older than 10 minutes, in cmake/build_token.cmake (FR-004, FR-006)
- [ ] T008 [US3] Go on without the line when a ticket can't be written, renamed or understood; one `no-queue` line with the reason in waits.log; the time limit holds, in cmake/build_token.cmake (FR-008, FR-009)
- [ ] T009 [US3] Leave the reserved token outside the line in cmake/build_token.cmake (FR-007)
- [ ] T010 [US3] Cases others_do_not_block, old_ticket_deleted, reserved_token_exempt, unreadable_ticket and no_queue_folder in tests/governance/build_token_queue_test.cmake (FR-002, FR-004 to FR-009)

## Phase 5: User Story 2 - A place is not lost by giving up (P2)

**Goal**: the same folder gets its old place back within 10 minutes.

**Independent Test**: cases 4 and 5 of the same file

- [ ] T011 [US2] Mark the ticket as left at exit code 2 and 3; take the oldest left or dead ticket of the same folder and line back at the next call, in cmake/build_token.cmake (FR-005)
- [ ] T012 [US2] Cases place_kept and place_kept_after_timeout in tests/governance/build_token_queue_test.cmake (FR-005)

## Phase 6: Polish

- [ ] T013 Register governance.build_token_queue (600 s) in tests/governance/CMakeLists.txt, scope full in tests/gate_scope.cmake, and its entry in tests/governance/dispositions.json
- [ ] T014 Run `ctest -R "^governance\.build_token"` through the test token: the new test and the three existing ones pass (FR-003, FR-011, SC-005); name the log
- [ ] T015 Show the three faults of quickstart.md red through CTest; name the logs
- [ ] T016 Renew tests/test-audit.tsv (one new row) in a last commit of its own
- [ ] T017 After the roll-out, look through waits.log of one evening for a caller that a later one passed (SC-004); record the result

## Requirement and case

| Requirement | Shown by |
|---|---|
| FR-001 | cases 9 and 10 |
| FR-002 | cases 1 and 2 |
| FR-003 | the existing cases of governance.build_token |
| FR-004 | cases 2 and 9 |
| FR-005 | cases 2, 4 and 5; **the kept place after a kill has no case** |
| FR-006 | case 3 |
| FR-007 | case 6 |
| FR-008 | cases 7 and 8 |
| FR-009 | case 8 |
| FR-010 | **no case**; tried once by hand by the build engineer: an older copy held the token, the new one waited and got it after 16 s, exit code 0 |
| FR-011 | the existing cases of governance.build_token, _pools and _reserve |

## Dependencies

T001 → T002 → US1 (T003 to T006) → US3 (T007 to T010) and US2 (T011, T012) → T013 → T014, T015 → T016 → join → T017. US2 and US3
don't need each other, but all edit the same two files, so no task is marked [P].

## Strategy

US1 alone gives the order, but isn't safe to use without US3. US1 and US3 together are the smallest useful part.
