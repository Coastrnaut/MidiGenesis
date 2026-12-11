# Tasks: Evidence backend field (MG-1221)

**Input**: spec.md, plan.md, data-model.md, contracts/cell-backend.md, research.md
**Tests**: requested (spec SC-001..SC-004, constitution V): one cmake -P test over synthetic `mock: true` fixtures.

## Phase 1: Setup

- [ ] T001 Add `cli_backend.cpp` to `mg_evidence_lib` sources in tools/evidence/CMakeLists.txt and declare `std::vector<Command> cliBackendCommands();` in tools/evidence/commands.h, registered in tools/evidence/commands.cpp

## Phase 2: Foundational

- [ ] T002 Write tools/evidence/cli_backend.h: contract constants (schema `mg.evidence.cell_backend/1`, the 10 isolation items, the 4 cannot-match minimum items, CLI-only field list), `struct CellRecord` and `struct CellSet`, and `CellSet validateCellRecords(const std::string& text)` throwing `EvidenceError(kExitRefused, "backend_fields.<detail>", "line L cell <id>: <field>: <reason>")`

## Phase 3: User Story 1 - every cell names its backend (P1, MVP)

**Independent test**: fixtures/both.jsonl passes with `cells=2 api=1 cli=1`; a CLI cell without `cli_version` or a cell without `backend` is refused `backend_fields.missing`.

- [ ] T003 [US1] Implement common fields in tools/evidence/cli_backend.cpp: `cell_id` non-empty text, `attempt` "integer >= 1", `backend` "`api` or `cli`", `mock` boolean, `requested_model` non-empty, `loop_turn_budget` "integer 1..32", `turns_counted_by` "equals `backend`"
- [ ] T004 [US1] Implement CLI fields in tools/evidence/cli_backend.cpp: `cli_version` (`not_reported` only when `mock` is true), `cli_binary_sha256` and `transcript_sha256` "64 lower-case hex", `host` non-empty, `auth_mode` = `subscription`, `isolation_flags` with all 10 items, `cannot_match` holding the 4 items, `cost_basis` = `estimate_subscription`
- [ ] T005 [US1] Implement the `backend-fields --in FILE [--out FILE]` command (text `backend-fields: ok cells=N api=A cli=C`) in tools/evidence/cli_backend.cpp
- [ ] T006 [P] [US1] Fixtures tests/evidence/cli_backend/fixtures/both.jsonl (one API, one CLI cell, `mock: true`) and missing-field fixtures
- [ ] T007 [US1] Test script tests/evidence/cli_backend/fields.cmake and registration tests/evidence/cli_backend/cli_backend.cmake (CTest `evidence.r8_cli_backend_fields`, label evidence), included at the end of tests/evidence/CMakeLists.txt

## Phase 4: User Story 2 - contradictions refused (P2)

**Independent test**: each contradiction fixture is refused with its own code.

- [ ] T008 [US2] Refusals in tools/evidence/cli_backend.cpp: `api_has_cli_field`, `mismatch`, `unknown_backend`, `transcript_outside_out` (relative path starting `out/`, never opened), `cannot_match_incomplete`, `isolation_incomplete`, `cli_version_unreported`, `range`, `format`, `duplicate`, `empty`, `parse`, `secret_field` (top-level names containing `api_key`, `apikey`, `auth_token`, `access_token`, `authorization`, `credential`, `password`, `secret`; value never printed)
- [ ] T009 [P] [US2] One fixture per refusal under tests/evidence/cli_backend/fixtures/ and the cases in fields.cmake, each asserting no report was written

## Phase 5: User Story 3 - report (P3)

- [ ] T010 [US3] Canonical report `mg.evidence.backend_fields_report/1` (cells in input order, counts) written with `--out` in tools/evidence/cli_backend.cpp
- [ ] T011 [US3] fields.cmake: run twice, compare report bytes

## Phase 6: Polish

- [ ] T012 Build (agent-ninja-release via the build token) and run `ctest -R "^evidence\.r8_cli_backend_fields$"`
- [ ] T013 Add test-audit rows for the new tests (tests/test-audit.tsv, BLESS) and run `^(governance|docs)\.`

## Dependencies

T001 -> T002 -> T003/T004 -> T005 -> T007; T008 after T004; T010 after T005. US2 and US3 depend on US1's validator only.

## Parallel examples

T006 and T009 (fixtures) can be written beside T003..T005.

## Strategy

MVP = US1 (the ledger acceptance). US2 and US3 follow in the same file.
