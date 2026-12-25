# Tasks: MG-1163 every-test audit record (OD-R8-15)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/test-audit.md, quickstart.md
**Tests**: `governance.test_audit_complete` planted cases are written first and must fail before the check exists.
**Start condition**: MG-1005 and MG-1004 tools on the base (pending on the ledger; pipelined). The tiers.cmake output
is coordinated with MG-1014's owner. Builds through the build token, tests through the test pool, `-j 8` below-normal;
stop only processes you started.

## Phase 1: Setup

- [X] T001 Add tools/repo_check/checks/test_audit.cpp (subcommand `test-audit`, registered like `test-census`), add it
  to tools/repo_check/CMakeLists.txt and add `test-audit` to tests/governance/r8/repo_check_subcommands.txt (MG-1028
  rule)
- [X] T002 Create tests/governance/r8/test_audit/ with planted census files (schema `mg.test_census/1`, 2
  configurations, 6 tests) and a README.md naming each case and its expected exit and DEFECT line

## Phase 2: Foundational

- [X] T003 In test_audit.cpp: census reader (facts columns only, FR-011: never read `cases`, `assertions`,
  `consumers`, `safety_group`, `disposition`, reviewer columns), table reader/writer for `tests/test-audit.tsv`
  (`# schema: mg.test_audit/1`, `# signoff_required: no|yes`, `# signers: ...`, column header, rows sorted by id), key
  (test, config), options per contracts/test-audit.md, exit codes 0/1/2

## Phase 3: User Story 1 - generate one row per pair (P1) MVP

**Independent test**: N planted pairs -> N rows with unique ids; regenerating after one added test keeps old rows
byte-equal and adds one.

- [X] T004 [P] [US1] Planted cases: fresh (no table), add-one (signed table + one new census test), vanish-one (one test
  removed), other-config (table rows of a configuration not in the census stay untouched, FR-012)
- [X] T005 [US1] Implement `--write`: facts columns per FR-001 (`properties` as
  `labels=..;run_serial=..;timeout=..;resource_lock=..;processors=..;disabled=..`, `wall_s` from `timing_s`, `cpu_s`
  "`unknown` unless the census timing kind is CPU", `fingerprint`, `needs_review`, `status` "`in census` or `not in
  census`"); new ids `AUDIT-NNNNN` from highest + 1 in (config, name) order, never reused; review columns untouched
- [X] T006 [US1] Write tests/governance/r8/test_audit.cmake (driver: runs each planted case in a scratch copy, checks
  exit code and output lines, byte-compares tables, runs `--write` twice for stability) and register
  `governance.test_audit_complete` in tests/governance/CMakeLists.txt (PASS_REGULAR_EXPRESSION `test_audit.cmake: all
  cases ok`, LABELS governance, TIMEOUT 300); add its row to tests/governance/dispositions.json (MG-1004 rule)

## Phase 4: User Story 2 - completeness check (P1)

**Independent test**: missing, duplicate, empty-column and unsigned-under-`yes` cases fail by name; complete signed
table passes; unsigned under `no` passes with the count.

- [X] T007 [P] [US2] Planted tables: complete-signed (pass), missing-pair, duplicate-pair, duplicate-id,
  empty-disposition-yes, unsigned-yes, unsigned-no (pass, `unsigned=1`), bad-disposition (`maybe`), bad-signoff
  (`eng`), governance-row-without-dispositions-row
- [X] T008 [US2] Implement `--check`: DEFECT kinds of data-model.md; disposition "one of `keep`, `fast`, `extended`,
  `release`, `retire-candidate`, `unknown`"; sign-off `<reviewer> <YYYY-MM-DD>`; required review columns and
  unsigned rows fail only with `signoff_required: yes` (FR-010); governance rows with `dispositions.json` cells need a
  row in `--dispositions` (default tests/governance/dispositions.json, FR-008)
- [X] T009 [US2] Generate the real tests/test-audit.tsv with `--write` from the census of the Release build
  (`signoff_required: no`) and add the real-table run to test_audit.cmake (census from the build's
  `ctest --show-only=json-v1` listing via `mg_repo_check test-census`, as governance.r8_test_census does; FR-013)

## Phase 5: User Story 3 - slowest first and tier references (P2)

**Independent test**: slowest listing in descending wall time; a tier entry with an unknown id fails.

- [X] T010 [US3] In tests/tiers.cmake `_mg_tiers_apply`, also write `<build>/tiers/entries.tsv` (`test\ttier\tdisposition`
  per entry); check tests/cmake/tiers_test.cmake still passes; note the change to MG-1014's owner in
  specs/1163-mg-1163-every-test-audit-record-od-r8-15/evidence/divergence.md
- [X] T011 [US3] Implement `--tiers FILE` (an `extended` or `release` entry whose disposition is not an `AUDIT-NNNNN`
  id in the table is a DEFECT; `fast` entries need none) and `--slowest [--limit N]` (descending `wall_s`, `unknown`
  last, then by id); planted cases tier-unknown-id (`R8-AUDIT-9999`) and slowest-order
- [X] T012 [US3] Pass the build's `tiers/entries.tsv` to the real-table run in test_audit.cmake

## Phase 6: Polish

- [ ] T013 At the recording gate: add the core Release rows with `--write` from the gate's core build listing (agents
  never build the core presets, B6), so SC-004 covers both gate configurations
- [X] T014 Run targeted tests: `^governance\.(test_audit_complete|r8_test_census|r8_dispositions|r8_repo_check_list)$`,
  the tiers tests, `^(governance|docs)\.`; save logs in the evidence folder

## Dependencies

T001-T002 -> T003 -> US1 (T004-T006) -> US2 (T007-T009) -> US3 (T010-T012) -> Polish. Planted cases precede the code
they test and must fail first.

## Parallel examples

T004 and T007 (fixture files) together after T003; T010 (tiers.cmake) can run beside US2.

## Implementation strategy

MVP is US1 (the table exists with ids MG-1014 can name). US2 makes it a check; US3 closes MG-1014's existence check and
gives the review order.

## Gate 4c review (2026-12-25)

- T013 stays open: gate 4c ran only configure, build-release and test-product, so there is no core build listing to write the core Release rows from; it needs a gate with the core steps.
