# Implementation Plan: Import an archive with a locked transcript

**Branch**: `feat/g002-privacy` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1308-mg-1308-privacy-provider-song-workspace-musician-create/spec.md`

## Summary

An acceptance check on real files, no product change. A song (8 versions, 6 notes each) with one transcript protected
by a test-only keyed cipher (key A) is exported with ArchiveTranscripts::KeepProtected and imported with
importArchiveAsNewWorkspace into a new folder (SQLite store). Without any cipher the imported song opens, every version
reads and the main head exports to MIDI (compositionToSmf + writeSmf) with all its notes. Three opens with key B are
refused with ws.transcript.decrypt; the stored ciphertext, the transcript list and the MIDI bytes are identical before
and after; no plain text in the archive, the imported files or the messages; key A still opens the transcript. A planted
import (normal import, then TranscriptVault::remove of the transcript) is detected by the same verification.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg::ws (archive, archive_import, transcripts, service), mg_workspace_qt (SqliteWorkspaceStore,
sqliteStoreOpener), mg::midi (compositionToSmf, writeSmf)

**Storage**: SQLite song files in a QTemporaryDir

**Testing**: QtTest program in `mg_qt_tests`, registered as `backlog.cap_0022.ac01_import_archive_locked_transcript`

**Target Platform**: Windows x64 of record; Linux, macOS development

**Project Type**: desktop application (core + Qt workspace adapter)

**Performance Goals**: N/A (small song)

**Constraints**: test-only cipher clearly not a real cipher; no network; no provider

**Scale/Scope**: one check program, one CMake registration

## Constitution Check

- VII Privacy: verifies transcripts stay protected and plain text never leaks. PASS
- V Verification: acceptance check with a plant. PASS
- III Modular: test only; mg_core untouched. PASS

Post-design re-check: PASS.

## Project Structure

```text
tests/workspace_qt/import_locked_transcript_check.cpp   # the check (verification function + plant)
tests/workspace_saving.cmake                            # registration under the acceptance name
```

**Structure Decision**: beside MG-355's test_workspace_portable_transcripts in tests/workspace_qt.

## Complexity Tracking

None.
