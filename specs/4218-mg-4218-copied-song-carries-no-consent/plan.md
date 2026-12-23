# Implementation Plan: A copied, restored or archived song carries no provider consent

**Branch**: `fix/mg-4218-copied-song-consent` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A song consent of the studio command line also records the song's place: a SHA-256 fingerprint of the song folder's
full path and one of the identity of its database file (`workspace.sqlite`). A consent covers a song only at the same
place; a copy, restore or unpacked archive (another file) and a moved song (same file, other path) show no consent with
a note saying why. Consents recorded before this change keep covering and are tied to the place where a writing command
first uses them.

## Technical Context

**Language/Version**: C++20, CMake presets (Windows MSVC primary; Linux and macOS development platforms)
**Primary Dependencies**: mg_core (consent store, Qt-free), the platform seam (`include/midigenesis/core/file_identity.h`),
the studio command line (`src/cli/studio`), Qt only in the window facade (`src/qt/consent.cpp`) and the tests' SQLite store
**Storage**: the per-user consent store `consent-store.json` (schema `mg.consent.store/1`, unchanged name; two optional
fields added to song grants)
**Testing**: CTest; new `cli.consent_place` (mg_qt_tests program over real SQLite song folders); existing
`cli.r6_consent_single_store`, `backlog.mg2443.*` consent cases and the studio parity check stay green
**Target Platform**: Windows x64 (runs of record), Linux, macOS
**Constraints**: mg_core never links Qt; no `_WIN32` outside the platform seam; the store holds no paths; offline tests

## Constitution Check

- Qt-free core: the place is computed in mg_core with the platform seam (pass).
- Privacy: the store keeps fingerprints only, never the path (pass); fail closed when the place cannot be read (pass).
- Offline default: the tests use the mock scope and a scratch store, nothing is sent (pass).
- Platform seams: file identity has one Windows and one POSIX implementation in src/platform (pass).
- Historical fixtures: no golden or export byte changes; the consent store file gains fields only on new grants (pass).

## Design

| Piece | File | Change |
|-------|------|--------|
| File identity | include/midigenesis/core/file_identity.h, src/platform/file_identity_windows.cpp, src/platform/file_identity_posix.cpp (kept out of platform.h so only its users recompile) | `fileIdentity(path)` -> optional text (volume and file number); `comparablePath(path)` (absolute, normalised; lower-case on Windows) |
| Song place | include/midigenesis/workspace/consent_store.h, src/workspace/consent_store.cpp | `SongPlace{pathKey, fileKey}`, `songPlaceOf(folder)` (no place only for an empty folder text or a missing file; every other file system error is `ws.consent.place`); `ConsentGrant.place/file`; `recordSongConsent(..., place)`; `findSongConsent(..., place, note)`; replacement only at the same place; legacy grants bound on first writing use |
| Command line | src/cli/studio/studio_provider.cpp | pass `songPlaceOf(inv.projectDir)`; `consent show` adds `note` and `note_text`, `place_file` and `place_file_text`; the provider refusal names the reason |
| Window facade | include/midigenesis/qt/consent.h, src/qt/consent.cpp | `songGrant(song, scope, songFolder)`: the folder is required (`ws.consent.place_required` without it); `songGrantInMemory(song, scope)` for a song without a folder |
| Page | docs/cli/README.md | the consent paragraph describes the place rule and the limitation |
| Test | tests/cli/studio/consent/consent_place_check.cpp, tests/cli/studio/consent/consent.cmake; tests/cli/studio/consent/consent_single_store.cpp | `cli.consent_place`; `cli.r6_consent_single_store` modes `cross` (the required folder) and `place` (errors, through the two test hooks for the file's status and identity) |

## Project Structure

Only the files in the Design table change; the spec folder holds spec, plan, research, data model, contract,
quickstart, checklists and tasks.

## Complexity Tracking

None.
