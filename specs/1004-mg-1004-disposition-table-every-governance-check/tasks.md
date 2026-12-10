# Tasks: Disposition table for every governance check (MG-1004)

**Input**: Design documents from `specs/1004-mg-1004-disposition-table-every-governance-check/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Tests**: requested by the spec (FR-003, FR-005..FR-008): self-tests and CTest drivers are part of each story.

## Phase 1: Setup

- [X] T001 Create tools/repo_check/checks/dispositions.cpp with the two `MG_REPO_CHECK` registrations (`dispositions`, `run-honesty`) and empty run/self-test bodies; reconfigure the slot build tree (globbed checks) through the build token

## Phase 2: Foundational

- [X] T002 Add the json-v1 test-list reader inside tools/repo_check/checks/dispositions.cpp (MG-1005 contract: `kind` = `ctestInfo`, `version.major` = 1, `tests[].name`; prefix `governance.`; duplicates once; zero names, missing file or wrong kind exit 2 naming the file)

## Phase 3: User Story 1 - one disposition row per governance test (P1)

**Goal**: the table and its check. **Independent test**: `dispositions --tests <json-v1>` prints `dispositions: OK (...)`.

- [X] T003 [US1] Write the `dispositions` self-test cases first in tools/repo_check/checks/dispositions.cpp: accepting table; MISSING; STALE; duplicate row; out-of-order row (`BAD <test>: order`); unknown disposition; empty invariant; empty reason; empty consumers; bad consumer form; empty mutation group; NO-MUTATION listed but accepted; list not ctestInfo; zero governance tests; missing table (exit 2)
- [X] T004 [US1] Implement `dispositions` per FR-001/FR-002 and contracts/cli.md: fields `test`, `invariant` (non-empty), `consumers` (non-empty; `gate`, `ci`, `ledger-record`, `preset:<name>`, `label:<name>`, `test:<name>`), `mutation_group` (non-empty; `none` or a name), `disposition` (`keep`, `migrate-to-typed-data`, `retire-candidate`, `undecided`), `reason` (non-empty); rows sorted by `test` (byte order); summary line with per-disposition counts and the NO-MUTATION count
- [X] T005 [US1] Write tests/governance/dispositions.json (schema `mg.r8.dispositions/1`) once from the registered tests per research R2 (invariant from the check summary, registration comment or pass expression; consumers `gate`, `ci` and `label:<x>`; mutation group per the clarification rule; disposition `keep` or `undecided` with reason); review the rows in the diff
- [X] T006 [US1] Write tests/governance/r8/dispositions_list.cmake: run `ctest --show-only=json-v1` in the build tree (`-DBUILD_DIR`, `-DCONFIG`) into its work folder, then `mg_repo_check dispositions --root <repo> --tests <file>`; fail on a non-zero ctest exit

## Phase 4: User Story 2 - oracle isolation negative configure (P1)

**Goal**: R8F03-AC05. **Independent test**: `oracle isolation: OK (3/3 contaminated refused, 1/1 clean accepted, real list clean)`.

- [X] T007 [P] [US2] Write tests/governance/r8/oracle_project/CMakeLists.txt: includes the repository's cmake/MidiGenesisOracles.cmake (path passed in), an INTERFACE `mg_core` stand-in, planted targets `planted_link` (links `mg_core`), `planted_include` (include dir with a `midigenesis/` header folder), `planted_utility` (source including a header under a `src/` folder), all in list `planted`, and `clean_oracle` in list `clean`; with the fixture sources beside it
- [X] T008 [US2] Write tests/governance/r8/oracle_isolation.cmake: configure the project into `<work>/build` (fresh folder each run, generator of the caller), run cmake/OracleIndependence.cmake on the planted list (expect a defect line for each of the 3 targets), on the clean list (expect `0 defects`), and on the repository's real list `<build>/oracles/oracles.targets` (expect `0 defects`; a missing real list fails the driver, never a pass); pass `-DROOT=<repository>` to every OracleIndependence run so `src/` includes are recognised; print `oracle isolation: OK (...)` only when all hold

## Phase 5: User Story 3 - planted runners and run-honesty (P1)

**Goal**: R8F03-AC06. **Independent test**: `run_honesty.cmake: all N cases ok`.

- [X] T009 [US3] Write the `run-honesty` self-test cases first in tools/repo_check/checks/dispositions.cpp: honest log; empty log; no case lines; FAIL case with correct last line; misleading OK last line; `attempt 2` marker; CTest Failed-then-Passed lines for one test; missing log and invalid regex (exit 2)
- [X] T010 [US3] Implement `run-honesty` per FR-006 and contracts/cli.md (case line: after an optional `-- `, starts `ok ` or `FAIL `; last check: last non-empty line matches `--last`; retry: `attempt <n>` with n >= 2, or a CTest Failed result line followed by a Passed one for the same test)
- [X] T011 [P] [US3] Write planted runners under tests/governance/r8/honesty_runners/: `early_exit.cmake` (returns before any case), `misleading_ok.cmake` (prints `OK` but not the final line), `retry_pass.cmake` (fails attempt 1, passes attempt 2, printing `attempt <n>`), `honest.cmake` (cases then final line)
- [X] T012 [US3] Write tests/governance/r8/run_honesty.cmake: run each runner with `cmake -P`, capture its log, run `mg_repo_check run-honesty --log <log> --last <regex>`, check the expected finding per runner (`NO-ASSERTIONS`, `MISSING-LAST-CHECK`, `RETRY-PASS`, accepted), write `<work>/<case>/failure.txt` for each refusal, print `-- ok`/`-- FAIL` per case and `run_honesty.cmake: all N cases ok`

## Phase 6: Polish and cross-cutting

- [X] T013 Register in tests/governance/CMakeLists.txt (S11, MG-1004 first): governance.r8_dispositions, governance.r8_dispositions_selftest, governance.r8_oracle_isolation, governance.r8_run_honesty, governance.r8_run_honesty_selftest with the pass expressions of contracts/cli.md, labels `governance`, TIMEOUT 600; add the parity records to tests/repo_check/parity/r8-g1.json and the honesty reasons to tests/r6/end_user_paths/honesty-reasons.json; every new driver starts with cmake_minimum_required
- [X] T014 Reconfigure and build mg_repo_check through the build token; run `ctest -R "^governance\.r8_(dispositions|oracle_isolation|run_honesty)"`, `^governance\.(r6_repo_check_batch_parity|r6_test_honesty|cmake_script_policy|oracle_independence)$` and `^(governance|docs)\.` through the test token (`-j 4 --timeout 900`); record results here
- [X] T015 Record the MG-1005 later-id ordering in the ledger notes at record time (lead) and in the G1 report; checklist count `grep -c "\- \[ \]" specs/1004-mg-1004-disposition-table-every-governance-check/checklists/*.md` is 0

## Dependencies

- T001 -> T002 -> (US1 T003-T006) ; US2 (T007-T008) independent of US1 ; US3 T009-T010 need T001 ; T011 independent.
- T013 after T006, T008, T012; T014 after T013.

## Parallel examples

- T007 and T011 (fixture files) while T003/T004 are written.

## Implementation strategy

MVP is US1 (the table and its check); US2 and US3 are independent proofs that land in the same branch.

## Results

- 2026-12-09, slot-1 Ninja Release build through the build token; CTest through the test token (`-j 4 --timeout 900`,
  logs C:\GIT\MidiGenesis-tmp\mg-1000-1004-governance\t7.log, t8.log, t9.log).
- Targeted (t7): 10/10 passed: governance.r8_dispositions, r8_dispositions_selftest (15 cases), r8_oracle_isolation
  (3/3 contaminated refused, 1/1 clean accepted, real list clean), r8_run_honesty (5 cases, failure records kept
  for the 3 refusals), r8_run_honesty_selftest (9 cases), r6_repo_check_batch_parity, r6_test_honesty,
  cmake_script_policy, cmake_script_policy_selftest, oracle_independence.
- `^(governance|docs)\.` (t8): 371/377 passed. The known failures named in the brief were r6_ledger_lint,
  r6_spec_frozen_at_gate, round6_migration (the MG-769 notes) and temp_leak. r6_evidence_build_record fails because
  Round 8 changed build inputs (cmake/integration_review.cmake, tools/ledger/CMakeLists.txt) after the MG-769 freeze
  (open question for the lead). r6_pin_manifest failed on an unclassified planted digest in the MG-1003 citation
  driver; it is fixed by a pin rule and a regeneration with cmake/goldens_update.cmake and passes on its rerun (t9, 1/1).
- Table: 323 registered governance tests, keep 311, undecided 12 (document checks), 0 migrate or retire (records
  only, no retirement here); 162 without a mutation group, listed as gaps for MG-1021/MG-1087.
- Later-id ordering after MG-1005: dispositions_list.cmake reads CTest json-v1 directly (MG-1005's planned
  contract); recorded here and in the G1 report; the lead names it in the ledger notes at record time.
