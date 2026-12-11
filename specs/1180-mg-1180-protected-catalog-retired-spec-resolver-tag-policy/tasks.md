# Tasks: Protected catalog, retired-spec resolver, tag policy (MG-1180)

**Input**: `specs/1180-mg-1180-protected-catalog-retired-spec-resolver-tag-policy/` (spec, plan, research, data model,
contracts/cli.md, quickstart)
**Start condition**: PARKED until rc.2, the owner's unpark, X06 and the owner's retirement amendment; MG-1003 and
MG-1086 recorded pass. Tests are requested by the spec (FR-007, FR-008).

## Phase 1: Setup

- [ ] T001 Record the before state: run `mg_ledger registration-unchanged --base HEAD` and save the 23 registration paths read from `tools/ledger/repath.cpp` to the feature's evidence notes (no edit to that file)
- [ ] T002 Create `tools/ledger/data/retirement-catalog.tsv` and `tools/ledger/data/tag-authorizations.tsv` with header rows only, fields in the order of data-model.md

## Phase 2: Foundational

- [ ] T003 Add catalog reading and row validation (formats from data-model.md: "full 40-character id", "64 lowercase hex characters", disposition "`retired` or `rolled-back`", key (mg_id, file) unique) in `tools/ledger/spec_archive.h` and `tools/ledger/spec_archive.cpp`
- [ ] T004 Add `spec-archive` dispatch with exit codes 0/1/2 and plain finding lines in `tools/ledger/commands.cpp`
- [ ] T005 Build the disposable-repository helper used by all four drivers (planted folders, one retirement commit, an MG-1086-style authorization record) in `tests/ledger_cpp/spec_archive_common.cmake`

## Phase 3: User Story 1 - A retired spec record still resolves to its exact bytes (P1)

**Independent test**: `governance.spec_archive_resolve` resolves every planted retired record to its recorded SHA-256 and size.

- [ ] T006 [US1] Implement `spec-archive resolve MG-NNNN FILE [--out PATH]` reading bytes through MG-1003's history reader at the row's revision and old path; return bytes only when SHA-256 and size match; codes `ARCHIVE_COMMIT_MISSING`, `ARCHIVE_PATH_MISSING`, `ARCHIVE_BYTES_DIFFER` in `tools/ledger/spec_archive.cpp`
- [ ] T007 [US1] Add the archived mode to the validators: features with retirement rows read records through resolve; all other features unchanged, in `tools/ledger/ledger.cpp`
- [ ] T008 [P] [US1] Write the resolve driver (success with all tags removed, no working-tree read, every transport disabled) in `tests/ledger_cpp/spec_archive_resolve.cmake`
- [ ] T009 [P] [US1] Write the migration driver (retire planted folders, then every former reader reads equal bytes through resolve; then a rollback row restores them) in `tests/ledger_cpp/spec_archive_migration.cmake`

## Phase 4: User Story 2 - The catalog shows what is protected and what was retired (P1)

**Independent test**: `governance.spec_archive_negative` shows each planted negative case failing with its own code.

- [ ] T010 [US2] Implement `spec-archive catalog-check [--base REV]` (base lines must be the first lines, unchanged and in order; `CATALOG_EDITED`, `CATALOG_ROW_REMOVED`, `CATALOG_FIELD_MISSING`, `CATALOG_DUPLICATE`, `CATALOG_PROTECTED`) in `tools/ledger/spec_archive.cpp`
- [ ] T011 [US2] Implement `spec-archive protected-check` (kind `bytes`: same SHA-256 and size; kind `present`: path exists; inside-a-folder rule; `PROTECTED_CHANGED`, `PROTECTED_MISSING`) in `tools/ledger/spec_archive.cpp`
- [ ] T012 [US2] Generate `tools/ledger/data/protected-catalog.tsv` once from MG-1183's `tests/docs/parked_plan/protected.tsv` (kind `present`), the evidence files named by passed ledger records and the MG-769 freeze record's run records (kind `bytes`), and the registration paths of `tools/ledger/repath.cpp` (kind `present`)
- [ ] T013 [US2] Write the negative driver covering missing commit, missing path, byte mismatch, edited row, removed row, protected path in a retirement row and a changed `bytes` protected file (7 of the 8 FR-008 cases; the unauthorized tag case is in T015) in `tests/ledger_cpp/spec_archive_negative.cmake`

## Phase 5: User Story 3 - Tags only on the owner's word (P2)

**Independent test**: `governance.spec_archive_tag_policy` fails on an unauthorized or moved `archive/` tag and passes with a matching row.

- [ ] T014 [US3] Implement `spec-archive tag-check` over tags starting with `archive/` (`TAG_UNAUTHORIZED`, `TAG_MOVED`) in `tools/ledger/spec_archive.cpp`
- [ ] T015 [US3] Write the tag policy driver in `tests/ledger_cpp/spec_archive_tag_policy.cmake`

## Phase 6: Polish

- [ ] T016 Register the four tests (labels governance;ledger_cpp) in `tests/ledger_cpp/CMakeLists.txt`
- [ ] T017 Time resolve and a 1,000-row catalog check (each under 10 s, FR-013) and record the numbers in the feature's evidence notes
- [ ] T018 Run `mg_ledger registration-unchanged` against T001's base and `git diff --name-status` to show no `D` or `R` entry under `specs/` or `.autonomy/evidence/` and no tag change (FR-009, FR-010)

## Dependencies

Setup, then Foundational, then US1 and US2 (independent of each other after T005), then US3, then Polish. T012 needs
MG-1183's protected list to exist.

## Parallel examples

- T008 and T009 (different driver files) after T006 and T007.
- T013 and T015 once their commands exist.

## Implementation strategy

MVP is US1 (byte-exact resolution); US2 adds the catalogs' guards; US3 the tag policy. One group branch, one gate.
