# Tasks: Retired negative harnesses keep their failure reasons (MG-2738)

**Input**: spec.md, plan.md, research.md, data-model.md

## Phase 1: User Story 1 - negatives with reasons (P1)

- [X] T001 [US1] Add `negativeCoverage()` (MG-866), `noNegativeHarness()` (studio-cli with evidence) and the two rules
  ("replaces a harness but records no negative case"; "negative case records no failure reason") in
  tools/repo_check/checks/batch_parity.cpp; empty digest `e3b0c44298fc1c14`
- [X] T002 [US1] Add planted self-test records negative-coverage-clean, -input-error-clean, -missing, -selftest-only, -no-reason, -other-feature-clean in
  tools/repo_check/checks/batch_parity.cpp

## Phase 2: User Story 2 - trace (P2)

- [X] T003 [P] [US2] Write specs/2738-mg-2738-extends-mg-866-round-6-python-test-folders-to-ctest-claims-d/trace.md
  (AC-1..AC-3 to MG-866/867/868/869 and their tests)

## Phase 3: Polish

- [X] T004 (2026-12-25: run in full by windows-ci run 51726190600 on main 462811aa3e, success; governance.r6_repo_check_helpers and its two shards, which hold the batch-parity self-test since governance.r6_repo_check_batch_parity was retired, Passed, and so did every governance and docs test but two skipped ones, governance.r6_corpus_census and governance.r8_dep_graph_fixture) Build mg_repo_check and run `^governance\.r6_repo_check_(batch_parity|helpers)$` and `^(governance|docs)\.`
  through the test token (SC-001, SC-002)
  (Note 2026-12-12: run deferred to the final test run; compiled only. The self-test binary built before the fix failed `negative-coverage-no-reason` (the case was not planted); the rebuilt cases are written, not run)

## Dependencies

T001 -> T002 -> T004; T003 independent.

## Phase 4: Convergence

- [X] T005 The case "missing" of the studio-cli self-test added a key instead of leaving one out and accepted any refusal; it now leaves out `dry_run` and expects `$: missing dry_run`, so the exception's evidence "each with its expected reason" is true, tools/repo_check/checks/studio_cli.cpp (written, not run) per US1 (contradicts)

## After the outside read of 2026-12-30

- [ ] T006 tools/repo_check/checks/batch_parity.cpp: `--negatives` applies the rules of FR-001 and FR-002 to the committed records of MG-866, registered
  as `backlog.mg_2738.sc001_real_records_covered` in tests/repo_check/batches/mg-2738.cmake, per SC-001. Planted fault: a committed record without
  its negative case
  Facts for the reader (2026-12-31): `backlog.mg_2738.sc001_real_records_covered` no. 3609 Passed in gate 37 (68740bde79, run 20261231T091106Z) and no. 3613 in gate 38 (61ca852466, run 20261231T112840Z). The planted
  fault has no patch and has not been run.

## Gate 4c review (2026-12-25)

- T004 (closed later the same day from the CI full run): governance.r6_repo_check_batch_parity is retired and governance.r6_repo_check_helpers (and its shards) are not in gate 4c's product run.
