# Implementation Plan: MG-491 Optional encrypted transcripts

**Branch**: `worktree-agent-afb2dbbf6867cc385` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Migration `0004_provider_transcripts.sql` (user_version 4) adds `transcript_settings` (singleton: enabled, retention
1..365 days) and `provider_transcripts` (one per MG-490 audit row: scheme, ciphertext, ciphertext SHA-256, plaintext
size, created/expiry). The Qt-free `TranscriptVault` (`include/midigenesis/workspace/transcripts.h`) enforces default
off, the re-redaction check, size bounds and expiry, and talks to an abstract `TranscriptCipher`; it never writes
plaintext and stores nothing when the cipher fails. `DpapiTranscriptCipher` (`include/midigenesis/qt/transcript_cipher.h`,
mg_qtsupport, Crypt32) implements current-user DPAPI with an application entropy and CRYPTPROTECT_UI_FORBIDDEN.
The SQLite adapter turns on `secure_delete` (read back) so deleted ciphertext is zeroed in the database file; delete
also overwrites the ciphertext before removing the row.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: mg_core workspace + ai privacy (redactText); mg_qtsupport (Win32 DPAPI); mg_workspace_qt (SQLite)
**Storage**: migration 0004; adapter pragma secure_delete=ON
**Testing**: `core.transcript_vault_standalone` (test cipher, labelled as such), `test_transcript_dpapi` (real DPAPI round trip, wrong entropy, foreign/corrupted blob, vault on SQLite, no marker or deleted ciphertext in files), schema checks
**Constraints**: core stays Qt-free and has no cipher of its own; no plaintext fallback; default off
**Scale/Scope**: <= 1 MiB plaintext per transcript; one per audit row

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: vault + cipher interface in core; DPAPI in mg_qtsupport |
| V Test-first | Pass: red build |
| VI Honest | Pass: cross-account decryption is owner-only and not claimed; entropy/foreign-blob tests stand in |
| VII Privacy | Pass: opt-in, redacted, encrypted, deletable, secure_delete; residual copies documented |
| Studio 2.0 | Pass: section 5 transcript rules; through the store port |

Post-design re-check: pass.

## Project Structure

```text
src/workspace/schema/0004_provider_transcripts.sql (+ cmake, schema.cpp, schema.h)
include/midigenesis/workspace/store.h, src/workspace/store.cpp, src/workspace_qt/sqlite_store.cpp
include/midigenesis/workspace/transcripts.h, src/workspace/transcripts.cpp
include/midigenesis/qt/transcript_cipher.h, src/qt/transcript_cipher.cpp
tests/core_standalone/transcript_vault_check.cpp, tests/qt/test_transcript_dpapi.cpp
schema tests/oracles, tests/CMakeLists.txt, docs
```

## Complexity Tracking

secure_delete is a connection setting of the adapter (MG-323 sets and verifies connection pragmas); it costs extra
writes on deletes, acceptable for a desktop workspace and required for deletion to mean deletion in the file.
