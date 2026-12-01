# Tasks: MG-490 Audit persistence

**Input**: specs/490-mg-490-audit-persistence/ (plan, spec, data-model, contracts/provider-audit.md, research)
**Tests**: required (constitution V), written first.

## Phase 1: Setup

- [X] T001 Confirm MG-485 (migration 0002, provider attempts, PersistentBudgetProvider) and the MG-180 audit hashing are on the branch

## Phase 2: Foundational (tests first)

- [X] T002 Write src/workspace/schema/0003_provider_audit.sql per data-model.md ("PRAGMA user_version = 3"; STRICT; "session_label 1..64 bytes"; "role 1..32"; "provider_profile 1..64"; "model <= 128 bytes"; "request_id <= 128"; 64-hex hashes; "tools <= 4000"; outcome IN (completed, failed, refused); "http_status 0..999"; FKs to provider_attempts, blobs, candidates, revisions, all indexed; response_hash iff completed; linked_at iff result_hash); embed in cmake/MidiGenesisWorkspaceSchema.cmake; pin in src/workspace/schema.cpp; kSchemaVersion 3; provider_audit in requiredTables
- [X] T003 Declare ProviderAuditRecord, ResultLink and the port methods (appendProviderAudit, linkProviderAudit, providerAudit, providerAuditEntries, providerAuditForSession, providerAuditForResult, candidateExists) in include/midigenesis/workspace/store.h
- [X] T004 Declare ProviderAuditLog, ports, auditEntryFromExchange and PersistentAuditProvider in include/midigenesis/workspace/provider_audit.h
- [X] T005 [P] Write tests/core_standalone/provider_audit_check.cpp (append/read order, validation refusals, link rules, no text, decorator incl. refusal and attempt id)
- [X] T006 [P] Write tests/workspace_qt/test_provider_audit_sqlite.cpp (restart; exact result link via a committed revision's score blob; candidate link on raw-seeded rows; no prompt marker in database files; v2 -> v3 upgrade)
- [X] T007 Update schema expectations (tests/core_standalone/workspace_schema_check.cpp, tests/scripts/test_workspace_schema.py, tests/scripts/test_workspace_sqlite_oracle.py) and register tests in tests/CMakeLists.txt; record red phase .autonomy/evidence/MG-490/red-phase-build.log

## Phase 3: User Story 1 - provenance after restart (P1)

- [X] T008 [US1] Implement the memory store audit rows in src/workspace/store.cpp
- [X] T009 [US1] Implement the SQL audit rows in src/workspace_qt/sqlite_store.cpp (bound parameters only)
- [X] T010 [US1] Implement ProviderAuditLog in src/workspace/provider_audit.cpp

## Phase 4: User Story 2 - every exchange audited (P1)

- [X] T011 [US2] Implement auditEntryFromExchange, ports and PersistentAuditProvider in src/workspace/provider_audit.cpp
- [X] T012 [US2] Add the persistent_audit layer to include/midigenesis/qt/provider_factory.h and src/qt/provider_factory.cpp; test in tests/qt/test_provider_factory.cpp

## Phase 5: User Story 3 - strict linking (P2)

- [X] T013 [US3] Link validation (exists once, blob/candidate/revision exist) in src/workspace/provider_audit.cpp

## Phase 6: Polish

- [X] T014 Register S532 (and reuse) in docs/research; write docs/round3/research/mg-490-audit-persistence.md; update docs/guides/provider-operations.md
- [X] T015 Release build -j 16, targeted ctest, core-only build and ctest; logs in .autonomy/evidence/MG-490/
- [X] T016 Commit MG-490 scoped

## Dependencies

T001 -> T002..T004 -> T005/T006 [P] -> T007 (red) -> T008..T013 -> T014 -> T015 -> T016.

## Implementation strategy

MVP = US1 (stored and linked entries). US2 wires the decorator and factory; US3 hardens link rules.
