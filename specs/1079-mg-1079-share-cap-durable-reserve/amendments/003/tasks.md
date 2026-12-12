# Tasks: MG-1079 amendment 003, one durable budget journal

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/journal.md, quickstart.md in this folder
**Tests**: required (FR-015); written before the code they check. Builds and tests only through the token pools
(`agent-ninja-release`, `-j 8`, below normal), never in a quiet window.

## Phase 1: Setup

- [X] T001 Declare the API of contracts/journal.md (Rational, PotCap, JournalHeader, PriceStamp, Outcome, Totals,
  ReadOut, JournalOptions, BudgetJournal, ceilCostMicros, parseRational) in include/midigenesis/ai/budget_journal.h
- [X] T002 Declare `mg::platform::appendDurable(path, bytes, AppendOptions)` (codes `io.open`, `io.write`, `io.flush`,
  `io.disk_full`; test-only `failAt` = open | write | short_write | flush | disk_full) in include/midigenesis/core/platform.h

## Phase 2: Foundational

- [X] T003 Implement appendDurable in src/platform/platform_windows.cpp (CreateFileW FILE_APPEND_DATA OPEN_ALWAYS,
  WriteFile loop, FlushFileBuffers; ERROR_DISK_FULL and ERROR_HANDLE_DISK_FULL -> io.disk_full) and
  src/platform/platform_posix.cpp (open O_WRONLY|O_APPEND|O_CREAT|O_CLOEXEC, write loop, fsync; ENOSPC -> io.disk_full)
- [X] T004 Write the test program tests/ai/budget/budget_journal_check.cpp with child modes (`--child reserve|crash
  <point>|hold-lock`, plus `--zero-send-fixture <journal>` for T020) and the case list of quickstart step 2, each case returning a failure count; the program prints
  `sends 0` and `budget_journal_check: OK (<n> cases)` only when every case passed; register `mg_budget_journal_check`
  and CTest `core.budget_journal_faults` (timeout 900, RUN_SERIAL) in tests/core/CMakeLists.txt

## Phase 3: User Story 1 - two processes never overspend (P1)

**Independent test**: race and boundary cases of `core.budget_journal_faults`.

- [X] T005 [US1] Implement header create/open/openOrCreate and replay in src/ai/budget_journal.cpp: header fields
  `schema` = `mg.budget_journal/1`, `kappa` "num/den" with num >= den > 0, `global_cap_micros` >= 0, `pots` name ->
  cap >= 0 (names letters, digits, `-`, `_`, `.`), refusals `journal.header_invalid`, `journal.exists`, `journal.not_found`
- [X] T006 [US1] Implement the lock (NamedProcessLock named `mgjournal-<32 hex of sha256(canonical path)>`, polled every
  10 ms for 30 s, `journal.lock_timeout`) and reserveRequest with the checked pot and global rules
  (`journal.over_pot`, `journal.over_global`, `journal.overflow`, `journal.invalid`) in src/ai/budget_journal.cpp
- [X] T007 [US1] Cases in tests/ai/budget/budget_journal_check.cpp: 20 races of two children for the last reservable
  amount (exactly one grant each time), cap met exactly, one micro-USD short, overflow refusal, two path spellings
  share one lock

## Phase 4: User Story 2 - no reservation lost (P1)

- [X] T008 [US2] Map appendDurable failures to `journal.io_open`, `journal.io_write`, `journal.io_flush`,
  `journal.disk_full`; the call fails and the caller sends nothing; a short write leaves a partial line, which the
  next open quarantines (FR-006), in src/ai/budget_journal.cpp
- [X] T009 [US2] Cases: each of the five planted faults returns its code, the file holds no complete new line, and the
  next open quarantines a planted half line, in tests/ai/budget/budget_journal_check.cpp

## Phase 5: User Story 3 - crash recovery (P1)

- [X] T010 [US3] Implement dispatch, settle (outcomes `charged`, `uncertain`, `rate_limited`, `spend_refused`,
  `not_sent`; `journal.unknown_id`, `journal.already_settled`) and quarantine to `<journal>.quarantine` (line number
  plus line; counted once per line number; readable worst case stays in H) in src/ai/budget_journal.cpp
- [X] T011 [US3] Cases: a child calls `terminateNow` before reserve, after reserve, after dispatch and after settle;
  the parent's read-out shows none, R, H (uncertain) and S; a second settle is refused; a corrupt line is quarantined
  and reported; a child killed while holding the lock does not block the parent, in tests/ai/budget/budget_journal_check.cpp

## Phase 6: User Story 4 - block reservations for NE6 (P1)

- [X] T012 [US4] Implement reserveBlock (pot rule with kappa, global cap, headroom >= mU + kappa x H_unresolved;
  `journal.headroom`), dispatch inside a block (moves worst case from the block's R to H; more than the block's R is
  `journal.over_pot`), releaseRemainder and readOut in src/ai/budget_journal.cpp
- [X] T013 [US4] Cases: block grant, the three block refusals, dispatch inside a block, remainder release with a held
  request still in H, invariant read-out per pot and global, in tests/ai/budget/budget_journal_check.cpp
- [X] T014 [US4] Wire `openBlockJournal` in tools/evidence/ne6/driver.cpp to BudgetJournal::open(params.journalPath)
  with an adapter for reserveBlock/releaseRemainder (journal codes passed through as `journal_code`) (MG-1150 T025)

## Phase 7: User Story 5 and 6 - prices and 429 (P2)

- [X] T015 [P] [US5] Record `price_table_date`, `price_table_sha256` and rational `prices` on every reserve line;
  implement ceilCostMicros (checked, rounds up) in src/ai/budget_journal.cpp; case: two reservations under different
  price tables keep their own stamps and exact totals
- [X] T016 [P] [US6] Case: `rate_limited` charges 0 and leaves the pot open; `spend_refused` charges 0 and the
  read-out marks the key refused (journal line field `key_refused: true`), in tests/ai/budget/budget_journal_check.cpp

## Phase 8: Validation tool wiring (FR-013, minimal edit)

- [X] T017 In tests/tools/real_validation.cpp: a per-spend-file journal (`<spend file>.journal`, openOrCreate with one
  pot = the share, global cap = profile combined cap or share cap, kappa 1/1, `opening` = spend-file total); in the
  Claude branch after the existing checks: reserveRequest then dispatch before the dispatch record, settle after the
  reply (charged / uncertain / rate_limited / spend_refused / not_sent); pot refusal -> `budget.over_share`, global ->
  `budget.over_combined`, journal errors halt with their code; no record format changes (FR-013, FR-013a, FR-013b)
- [X] T018 Run the existing budget regressions (`test_real_validation_budget`, `core.budget_profile_parse`,
  `core.budget_share_open`) through the test token and confirm byte-identical records without a profile

## Phase 9: Polish

- [X] T019 Build Release through the build token; run `core.budget_journal_faults`, `^ne6\.`, the regressions of T018,
  `governance.qt_free_core` and `^(governance|docs)\.` through the test token with `--timeout 900`
- [X] T020 B2 record: run the built mg_budget_journal_check with `--zero-send-fixture` and write the output to
  evidence/b2-zero-send.md in this folder (research R8)
- [X] T021 Add a case that every journal and quarantine line holds only the fields of data-model.md (FR-015a: no
  prompt, reply, key or quote fields) in tests/ai/budget/budget_journal_check.cpp; update quickstart.md if a name changed; add pin classes and test-honesty reasons for any new hash literal
  or pass-pattern test (governance.r6_pin_manifest, governance.r6_test_honesty)

## Implementation notes

- T009/FR-004 wording: a refused check appends nothing; after an I/O fault the caller sends nothing and the file is
  counted on the safe side (contracts/journal.md): open/write/disk-full leave no line, a short write leaves a torn line
  that is quarantined with its readable reserve amount counted as held (on its pot, else on every pot), and a failed
  flush may leave the whole line, counted as reserved until settled or released.
- T014 also adds `BudgetJournal::blockState` (a block's remainder, release flag and held requests) for the MG-1151
  restart, and `platform::currentProcessId`.
- T017 deviation (minimal shared-file edit, FR-013b): the validation tool's journal header caps are open; the pot cap is
  the run's cumulative `--cap`, passed per request (`reserveRequest(..., potCapMicros)`), and the existing spend-file and
  combined-cap checks stay in force beside it. A pot refusal maps to `budget.over_share`; a journal I/O or lock error
  halts the run with its own code. A failed-before-sending reply is settled as `rate_limited` (charge 0) because the
  request was already dispatched in the journal.
- T021: the quarantine file holds copies of journal lines only (no other fields).

## Dependencies

T001-T004 first. US1 (T005-T007) before US2-US4. US4 T014 needs T012. T017 needs T006, T010. T019-T021 last.

## Parallel examples

T015 and T016 touch different parts and can run beside T014. Test cases (T007, T009, T011, T013) are written before the
code tasks of their story and fail until it lands.

## Implementation strategy

MVP = US1 + US2 + US3 (the money-safety core). US4 unblocks MG-1150/1151. The validation tool wiring comes last and
stays small because the S1 group edits the same file.
- T018/T019 (2026-12-11): the first targeted run found SC-007 of `test_real_validation_budget` over its 5 ms bound,
  because `journalReserve` re-read the whole spend file on every request for the journal's opening line. The spend
  file is now read only when the journal is created. All ne6 tests, `core.budget_journal_faults`, the other
  `core.budget_*` regressions, `governance.qt_free_core`, `r6_pin_manifest` and `r6_test_honesty` passed. Two new
  tests were added to `tests/test-audit.tsv` (`test-audit --write`). Failures not caused by this branch: main's CLAUDE.md is
  over its line budget (`governance.no_round_wording`), and four governance timeouts plus a `r6_drift_planted` timing
  check failed under machine load.
- T020: evidence/b2-zero-send.md (the journal half; the validation-tool half waits for MG-1127's transport spy).

## Phase 10: Convergence

- [X] T022 Settle a dispatched request that failed before sending as `not_sent` (not `rate_limited`) in `journalSettle` of tests/tools/real_validation.cpp per FR-007 (contradicts)
- [ ] T023 Record the validation-tool half of B2 (a real_validation `--dry-run`/`--mock` run through the journal with MG-1127's transport spy showing 0 sends) in evidence/b2-zero-send.md per FR-016 (partial); with the journal cached per path in real_validation it measures 3.4 ms
- [X] T024 Keep the validation tool within SC-007 (MG-1079: under 5 ms per request with a 10,000-line spend file): `BudgetJournal::reserveAndDispatch` writes a request's reserve and dispatch lines under one lock in one flushed append, and real_validation uses it. Before this change, three flushes per request measured 7.1-8.2 ms run alone. Case `reserve_and_dispatch` in tests/ai/budget/budget_journal_check.cpp per SC-007, FR-004 (partial); with the journal cached per path in real_validation it measures 3.4 ms
- T024 follow-up (gate G-R8-8, SC-007 at 5.7 ms with RUN_SERIAL): a durable append now writes through
  (Windows FILE_FLAG_WRITE_THROUGH, POSIX O_DSYNC) instead of a FlushFileBuffers/fsync of the whole file, and a
  settlement line is not flushed (a lost one stays held at its worst case). There were 10 paired runs under the test token
  against main's path (journal skipped through a temporary switch, not committed). In the pairs where main measured
  under 5 ms, the branch cost +0.04 to +2.7 ms more (median about +1 ms); the median over all pairs was +0.3 ms.
