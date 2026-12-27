# Implementation Plan: MG-4207 session record kept with the song, listed under Tools > Transcripts

**Branch**: `feat/mg-4207-session-audit-stored` (on `fix/mg-4171-session-audit`, main merged at 837576e347) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The studio's two AI chains (composer session, AI song flow) get the song's provider audit layer (MG-490) through the
same place that already binds the song's spend record (`MainWindow::applySpendSafety`). After each recorded exchange a
hook keeps the exchange's transcript in the song's encrypted store (MG-491) when transcripts are on, built with the
kept-transcript builder of MG-4171 (one redaction for the session audit and the song). Tools > Transcripts opens for any
open song, says why an empty list is empty, and expired transcripts are removed at opening and hourly. Approving a
composer-session AI change links the new head version's score to the exchange the change carries. A default portable
archive leaves the recorded exchanges out, and the person can delete all of them together with the transcripts.

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang development)
**Primary Dependencies**: mg_core (ai audit, workspace store, vault), mg_qtsupport (factory, platform cipher), mg_gui
**Storage**: the song workspace store (MG-490 rows, MG-491 transcripts); one connection per use from worker threads
**Testing**: core standalone check `core.mg4207_session_record_standalone`; offscreen studio test `test_mg4207_session_record`
**Target Platform**: Windows (DPAPI cipher keeps text); Linux/macOS: the unavailable cipher keeps none, said in the list
**Project Type**: desktop application over a core library
**Constraints**: Qt-free core; no network; no new writer of MG-180 files; no automatic resend; failures named, not retried
**Scale/Scope**: one row and at most one transcript per exchange (1 MiB plaintext cap of MG-491)

## Constitution Check

- II Qt-free core: new core code in src/ai and src/workspace only uses mg_core. Pass.
- Offline default / privacy: no network; text only when the person switched transcripts on, redacted, encrypted. Pass.
- Round 3 rule "single durable store": rows and text in the song workspace; no competing store. Pass.
- V verification: core check plus the person's-way studio test; run owed to the shared build. Pass with note.

## Design

1. `include/midigenesis/ai/audit.h`, `src/ai/consent/audit.cpp`: `keptTranscript(req, resp, policy)` (the MG-4171
   builder, now public; `RecordingProvider` calls it) and `keptAnswerText(transcript)` (answer text, then
   `tool_call <name> <id>: <redacted input>` lines).
2. `include/midigenesis/workspace/provider_audit.h`, `src/workspace/provider_audit.cpp`:
   - `OpenOnUseAuditPort` (one store connection per append, as `OpenOnUseBudgetPort`).
   - `PersistentAuditProvider::setRecordedHook(hook)`: called with the row seq, request and response after a successful
     append; never alters the answer. After a stored row the response carries the seq in
     `StructuredResponse::recordedExchange` (a record annotation, never sent, hashed or shown).
   - The exchange travels with the result: the role step keeps the used answer's `recordedExchange` in
     `Provenance::exchange` (orchestration/roles/role.cpp, both the single request and the tool loop's last answer), and
     `ProposalAuthor::fromProvenance` copies it for a provider's change only; `ComposerSessionService::approvedAuthor()`
     gives it to MainWindow, which links exactly that row with `ProviderAuditLog::link` (lead decision 2026-12-22).
3. `include/midigenesis/workspace/transcripts.h`, `src/workspace/transcripts.cpp`:
   - `keepExchangeTranscript(store, seq, req, resp, policy, cipher)`: false when transcripts are off (nothing done),
     true when kept, vault errors otherwise.
   - `OpenOnUseTranscriptPort` (one connection per call; optional read-only).
4. `include/midigenesis/qt/provider_factory.h`, `src/qt/provider_factory.cpp`: `PersistentAudit::onRecorded`
   (seq, request, response, chain privacy policy) passed to the layer.
5. `src/gui/mainwindow.{h,cpp}`: `applySessionRecord(o, role)` called from `applySpendSafety`; Tools > Transcripts port
   on demand (writable or read-only); `expireWorkspaceTranscripts()` at song open (`projectOpened`, and after the start
   attach) and on the hourly `workspaceTranscriptExpiryTimer`; `linkAcceptedScore()` on `aiChangeDecided(true)`;
   failures on the status line; a read-only song binds nothing and says once that nothing is kept; `transcriptNote()`
   for tests.
6. `src/gui/transcript_controls.{h,cpp}`: `transcriptEmptyLabel` with the empty-list reason;
   `setEncryptionAvailable(bool)`; `emptyReasonText()`.

7. Records without text (FR-008, FR-013, FR-014):
   - `kExchangeRecordsExclusion` (backup.h) is a named exclusion of its own and not part of `workspaceExportExclusions()`,
     so a manifest written earlier keeps its meaning. `exportArchive` sets it unless protected transcripts are kept or
     `ArchiveRequest::exchangeRecords` asks for the earlier content (used by the test of earlier archives; no user option).
     `SqliteWorkspaceStore::snapshotInto` removes the rows, the build events and the last-number note from the copy only.
   - `StoreTransaction::eraseProviderAudit` (memory and SQLite): all rows and their build events, refused while a
     transcript refers to one. SQLite keeps the last number in `view_preferences` and gives the next one after it.
   - `TranscriptVault::exchangeRecords` / `removeRecords` and the same two calls on the transcript ports.
   - transcript_controls: `transcriptRecordsLabel`, `transcriptDeleteRecordsButton`, `recordsText()`, `deleteRecords()`.

## Test regex

`^(core\.mg4207_session_record_standalone|test_mg4207_session_record|test_transcript_controls|core\.transcript_vault_standalone|core\.provider_audit_standalone|test_workspace_portable_transcripts|test_workspace_archive|test_history_portability|import_locked_transcript_check|test_ws_cli_backup|core\.archive_open_report.*|test_composer_journey|test_audit|test_provider_factory)$`

## Complexity Tracking

None.
