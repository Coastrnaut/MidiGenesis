# Tasks: Research ledger schema check

**Input**: Design documents from `specs/3444-mg-3444-research-ledger-schema-check/`
**Prerequisites**: plan.md, spec.md, research.md, contracts/research-records.md, quickstart.md
**Tests**: planted cases first (constitution Principle V).

## Phase 1: Setup

- [X] T001 Create `tools/repo_check/checks/research_records.h` and `tools/repo_check/checks/research_records.cpp`: subcommand `research-records` with `--part`, `--ledger`, `--self-test`, the single constant `docs/lab/paper/ledger.json`, the id form and the list of ids read from the ledger; add `research-records` to `tests/governance/repo_structure/repo_check_subcommands.txt`.

## Phase 2: User Story 1 - A broken research ledger is caught before it is merged (P1)

**Goal**: each mistake fails with its own reason. **Independent Test**: `governance.research_records_selftest` and `governance.research_ledger_schema`.

- [X] T002 [US1] In the self-test of `tools/repo_check/checks/research_ledger.cpp`, plant one good small ledger (passes; also with `current` null, a parent of two ids, an empty evidence list and an unnamed field that gives a note) and one bad copy per reason of contracts/research-records.md: missing top-level field, unknown schema, no items, missing and empty item field, evidence that is not a list, malformed id, duplicate id, unknown status `blocked`, parent `RP-9999`, circular parents, superseded without `superseded_by`, broken JSON, missing file; and one copy with three mistakes that must all be listed. Compare the whole reason text and the exit code.
- [X] T003 [US1] Implement the part `ledger` in `tools/repo_check/checks/research_ledger.cpp` (spec FR-003..FR-010) until T002 passes and the current file passes. (Implemented and compiled; run deferred to the final test run.) (2026-12-24: the current ledger passes, 771 items, group-logs/g9/live-research-ledger.log; research-records self-test OK (143 cases), selftest-research-records.log)

## Phase 3: Registration and evidence

- [X] T004 Register `governance.research_records_selftest` and `governance.research_ledger_schema` in `tests/repo_check/batches/research-records.cmake`, add `tests/repo_check/parity/research-records.json`, and the rows in `tests/governance/dispositions.json` and `tests/test-audit.tsv`.
- [ ] T005 Run quickstart.md steps 1-4 in the slot; read the time of step 3 (SC-003). (2026-12-31: `^(governance|docs)\.` is left out: the check's test is backlog.cap_0517.ac01_add_checker_research_ledger since cf1b87619f.) (run deferred to the final test run.)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005. MG-3445, MG-3446 and MG-3447 start after T001 in the same slot. MVP: T001-T004.

## Gate 4c review (2026-12-25)

- T005 stays open: quickstart steps 2-4 (the real research ledger, the step-3 time for SC-003) have no recorded run; the r6_repo_check tests it names are outside gate 4c. backlog.cap_0517.ac01_add_checker_research_ledger passed.
