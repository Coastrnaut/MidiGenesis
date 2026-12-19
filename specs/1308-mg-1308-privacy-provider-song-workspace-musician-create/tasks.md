# Tasks: Import an archive with a locked transcript (MG-1308)

**Input**: Design documents from `specs/1308-mg-1308-privacy-provider-song-workspace-musician-create/`

**Tests**: the acceptance check is the deliverable.

## Phase 1: Setup

- [X] T001 Register program `import_locked_transcript_check` (mg_workspace_qt) as `backlog.cap_0022.ac01_import_archive_locked_transcript` (RUN_SERIAL, offscreen environment) in tests/workspace_saving.cmake

## Phase 2: User Story 1 - imported song plays, transcript stays sealed (P1)

**Independent test**: protected export of an 8-version song with one keyed transcript, import into a new folder.

- [X] T002 [US1] Build the source song (8 versions, 6 notes each), save one transcript with key A, export with ArchiveTranscripts::KeepProtected in tests/workspace_qt/import_locked_transcript_check.cpp
- [X] T003 [US1] Write the verification (opens without a secret, every version reads, main exports to MIDI with every note; sealed snapshot = ciphertext + transcript list + MIDI bytes; 3 wrong-key opens refused with ws.transcript.decrypt and no plain text in messages; snapshot unchanged; no plain text in the archive or imported folder; key A opens the original text) in tests/workspace_qt/import_locked_transcript_check.cpp
- [X] T004 [US1] Run the verification on the real import, and on a planted import (import, then remove the transcript) that must be reported as missing, in tests/workspace_qt/import_locked_transcript_check.cpp

## Phase 3: Polish

- [X] T005 Build mg_qt_tests and run `backlog\.cap_0022\.|test_workspace_portable_transcripts`; record the result in quickstart.md

## Dependencies

T001 → T002 → T003 → T004 → T005.

## Implementation strategy

Single story; MVP is the whole item.
