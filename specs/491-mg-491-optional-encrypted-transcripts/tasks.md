# Tasks: MG-491 Optional encrypted transcripts

**Input**: specs/491-mg-491-optional-encrypted-transcripts/ (plan, spec, data-model, contracts/transcripts.md, research)
**Tests**: required (constitution V), written first.

## Phase 1: Setup

- [X] T001 Confirm MG-490 (migration 0003, audit rows) is committed on the branch and mg_qtsupport links Crypt32 (src/qt/CMakeLists.txt)

## Phase 2: Foundational (tests first)

- [X] T002 Write src/workspace/schema/0004_provider_transcripts.sql per data-model.md ("PRAGMA user_version = 4"; transcript_settings singleton, "retention_days INTEGER 1..365"; provider_transcripts "audit_seq INTEGER NOT NULL UNIQUE -> provider_audit.seq", "scheme TEXT IN ('dpapi-user-v1', 'test-only-v1')", "ciphertext BLOB, 1..2097152 bytes", "ciphertext_sha256 TEXT 64 hex", "plaintext_bytes INTEGER 0..1048576", "expires_at > created_at"); embed in cmake/MidiGenesisWorkspaceSchema.cmake; pin in src/workspace/schema.cpp; kSchemaVersion 4; required tables
- [X] T003 Declare TranscriptSettingsRecord, ProviderTranscriptRecord and port methods (transcriptSettings, transcript, transcriptForAudit, transcriptList, expiredTranscripts, putTranscriptSettings, insertTranscript, eraseTranscript) in include/midigenesis/workspace/store.h
- [X] T004 Declare TranscriptCipher, TranscriptVault in include/midigenesis/workspace/transcripts.h and DpapiTranscriptCipher in include/midigenesis/qt/transcript_cipher.h
- [X] T005 [P] Write tests/core_standalone/transcript_vault_check.cpp (test cipher labelled test-only)
- [X] T006 [P] Write tests/qt/test_transcript_dpapi.cpp (real DPAPI and the vault on a SQLite workspace file)
- [X] T007 Update schema checks/oracles and register tests in tests/CMakeLists.txt; record red phase .autonomy/evidence/MG-491/red-phase-build.log

## Phase 3: User Story 1 - off by default (P1)

- [X] T008 [US1] Implement settings in src/workspace/store.cpp, src/workspace_qt/sqlite_store.cpp and src/workspace/transcripts.cpp (default off; "retention 1..365")

## Phase 4: User Story 2 - encrypted to me (P1)

- [X] T009 [US2] Implement DpapiTranscriptCipher in src/qt/transcript_cipher.cpp (current user, application entropy, UI forbidden, zeroed buffers)
- [X] T010 [US2] Implement save/open in src/workspace/transcripts.cpp (re-redaction, size, audit row, single per audit, SHA-256 check, magic + JSON) and the transcript rows in both stores
- [X] T011 [US2] Enable and read back PRAGMA secure_delete in src/workspace_qt/sqlite_store.cpp; expose in diagnostics

## Phase 5: User Story 3 - expiry and deletion (P2)

- [X] T012 [US3] Implement list (metadata), remove, removeAll, purgeExpired (zero then delete) in src/workspace/transcripts.cpp and both stores

## Phase 6: Polish

- [X] T013 Register S533, S534 (reuse S454); docs/round3/research/mg-491-optional-encrypted-transcripts.md; docs/guides/provider-operations.md
- [X] T014 Release build -j 16, targeted ctest, core-only build and ctest; logs in .autonomy/evidence/MG-491/
- [X] T015 Commit MG-491 scoped

## Dependencies

T001 -> T002..T004 -> T005/T006 [P] -> T007 (red) -> T008 -> T009..T011 -> T012 -> T013 -> T014 -> T015.

## Implementation strategy

MVP = US1 + US2 (default off; encrypted save/open). US3 adds lifecycle.
