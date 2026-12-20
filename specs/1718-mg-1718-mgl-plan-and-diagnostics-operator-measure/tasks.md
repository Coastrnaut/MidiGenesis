# Tasks: Workspace provider-audit hash chain checked by validate (MG-1718)

**Input**: Design documents from `specs/1718-mg-1718-mgl-plan-and-diagnostics-operator-measure/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/audit-chain.md

Tests are requested by the spec (SC-004: `backlog.cap_0262.ac01_audit_chain_detects_edit`).

## Phase 1: Setup

- [x] T001 Add migration `src/workspace/schema/0011_provider_audit_chain.sql`: `PRAGMA user_version = 11`; `ALTER TABLE provider_audit ADD COLUMN chain_hash TEXT CHECK (chain_hash IS NULL OR (length(chain_hash) = 64 AND chain_hash NOT GLOB '*[^0-9a-f]*'))` and the same for `link_hash` (data-model: "NULL (unchained) or 64 lowercase hex")
- [x] T002 Embed 0011 in `cmake/MidiGenesisWorkspaceSchema.cmake`, pin its LF SHA-256 and register `{11, "provider_audit_chain", ...}` in `src/workspace/schema.cpp`, set `kSchemaVersion = 11` in `include/midigenesis/workspace/schema.h`

## Phase 2: Foundational (blocking)

- [x] T003 Add `std::optional<std::string> chainHash, linkHash` to `ProviderAuditRecord` in `include/midigenesis/workspace/store.h`
- [x] T004 Declare and implement in the Qt-free core (`include/midigenesis/workspace/provider_audit.h`, `src/workspace/provider_audit.cpp`): `auditChainText`, `auditChainHash(prev, record)`, `auditLinkHash(chain, record)`, `AuditChainReport verifyAuditChain(rows)` and `auditChainJson`, exactly per contracts/audit-chain.md (first chained row uses 64 zeros; reasons chain_mismatch, chain_missing, chain_malformed, link_mismatch, link_missing, link_unexpected)
- [x] T005 In-memory store `src/workspace/store.cpp`: append sets chainHash from the last chained row (64 zeros if none); link sets linkHash only when chainHash is set
- [x] T006 SQLite store `src/workspace_qt/sqlite_store.cpp`: append reads the last non-null chain_hash and writes chain_hash; link writes link_hash when chain_hash is set; every audit SELECT reads chain_hash, link_hash

## Phase 3: User Story 1 - edited row found (P1) MVP

**Independent test**: three rows, edit row 2's output tokens, validate reports broken at 2; untouched reports intact.

- [x] T007 [US1] `src/cli_ws/ws_cli.cpp` cmdValidate: read all audit rows, run verifyAuditChain, add problem `audit_chain_broken: provider audit row S: <reason>` when broken, text line `audit chain: ...` and JSON `auditChain` object per contract
- [x] T008 [US1] Test `tests/workspace_qt/test_ws_cli_audit_chain.cpp`: intact three-row chain (exit 0, intact, chained 3); each append-time field of row 2 edited in turn and the last row edited → broken at that row, exit 5; deleted row 2 → broken at 3; swapped rows → broken at 2; the database file SHA-256 is equal before and after every validate (FR-009); planted negative: a validate result ignoring the chain is shown to differ
- [x] T009 [US1] Register in `tests/workspace_cli.cmake`: `mg_add_qtest(mg_qt_tests test_ws_cli_audit_chain ...)` linked to mg_ws_cli and Qt6::Sql, plus `backlog.cap_0262.ac01_audit_chain_detects_edit` on the edited-row case

## Phase 4: User Story 2 - link edits found (P2)

- [x] T010 [US2] Extend `tests/workspace_qt/test_ws_cli_audit_chain.cpp`: linked row untouched → intact; linked_at edited → broken (link_mismatch); link_hash removed → broken (link_missing)

## Phase 5: User Story 3 - older workspaces stay valid (P2)

- [x] T011 [US3] Extend `tests/workspace_qt/test_ws_cli_audit_chain.cpp`: rows with NULL chain_hash before chained rows → intact with unchained count; NULL after a chained row → broken (chain_missing); an unchained row linked gets no link_hash
- [x] T012 [US3] Update tests that assert the current schema version 10 to 11 (tests/scripts/test_workspace_schema.cpp, tests/scripts/test_workspace_sqlite_oracle*.{py,cpp}, tests/core_standalone/workspace_*_check.cpp, tests/workspace_qt/test_workspace_*.cpp as needed)

## Phase 6: Polish

- [x] T013 Core check in the same test program for verifyAuditChain on in-memory rows (empty → empty; both stores give equal chain values for equal rows)
- [x] T014 Build the touched targets and run `-R "audit_chain|workspace|ws_cli"` through the test token; record results in the agent report

## Dependencies

T001-T002 → T003-T006 → T007 → T008-T009 → T010, T011; T012 after T002; T013-T014 last.
Parallel: T005 and T006 (different files) after T004; T010 and T011 touch the same test file (sequential).

## Implementation strategy

MVP is US1 (T001-T009); US2/US3 extend the same test file.

## Phase 7: Convergence

- [x] T015 Check older backups and archives through a private upgraded copy (`openBackupCopy` in `src/workspace/backup.cpp`, used by `checkCopy` and `verifyBackupForRestore`), since a read-only open cannot apply migration 0011; covered by `core.r6_archive_cross_version` (schema-10 fixture archive) per FR-004 (partial)
- [x] T016 Drop the 0011 columns in the test-only schema downgrades of `tests/workspace_qt/test_workspace_sqlite.cpp` and `test_prompt_history_sqlite.cpp`, and name schema 11 and migration 0011 in `docs/architecture/README.md` per FR-004 (partial)
