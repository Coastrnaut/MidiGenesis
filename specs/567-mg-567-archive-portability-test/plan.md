# Implementation Plan: MG-567 Archive portability test

**Branch**: `worktree-agent-aa2e56c0cdd6ee34e` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

A portability test in tests/qt (globbed; extra link mg_workspace_qt): build a song with a full life on a real SQLite file
(5 edits + undo on main, a named version, an alternative with 2 edits, a guided session and task, a stored MG-363 role
candidate, a request-journal receipt proposal, a provider audit row and a transcript saved with the real
`qt::DpapiTranscriptCipher` containing fake key-like text), compute its canonical state with a shared Qt-free header
`tests/support/portable_canonical.h` (MG-356 `persistenceFingerprint` + MG-390 `historyManifestToJson` + every version's
canonical music), export with `exportArchive` (default: transcripts excluded), scan the archive bytes, then run the helper
`tests/tools/fault_portable_import.cpp` (links mg_workspace_qt only) through `QProcess` with a different user-profile
environment and working directory to `importArchiveAsNewWorkspace` a renamed copy into a folder with spaces and
non-ASCII characters and print its canonical state; compare byte for byte. Finally the imported song is opened
read-only (every version, no transcripts) and the source is shown unchanged. No product change expected.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Core (QProcess), Sql
**Primary Dependencies**: archive export/import, persistence fingerprint (tests/support), history manifest,
candidate_store, request journal, provider audit, transcript vault, DPAPI cipher
**Testing**: `test_fault_archive_portability` (QtTest, RUN_SERIAL) + helper `fault_portable_import`
**Constraints**: no network; the helper must not link mg_qt (cipher, credentials, providers)

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass (shared canonical header is Qt-free) |
| VI Honest claims | Pass (another machine/account not claimed; process + environment stand-in) |
| VII No secrets in projects/exports | Pass (verified by byte scan) |
| Studio 2.0 portable archive, transcripts excluded by default | Pass |

## Project Structure

```text
tests/qt/test_fault_archive_portability.cpp
tests/tools/fault_portable_import.cpp
tests/support/portable_canonical.h
tests/fault_storage.cmake
docs/round3/research/mg-567-archive-portability-test.md
```
