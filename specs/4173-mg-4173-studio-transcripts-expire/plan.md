# Implementation Plan: Studio transcripts are deleted when their time is over

**Branch**: `fix/mg-4173-transcripts-expire` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/4173-mg-4173-studio-transcripts-expire/spec.md`

## Summary

MG-179's `TranscriptStore::purgeExpired` exists but has no caller (the planted fault). It also deletes entries whose
date cannot be read, deletes any `<safe-id>.json` it cannot parse (it reads such a file as zero entries and then
removes the "empty" file), and ignores a failed delete. The fix gives the store one expiry routine that reports what
it did (`TranscriptExpiry`) and a preview that deletes nothing. It touches only files it can prove the studio wrote,
keeps undated entries and names them, and names every failure. The provider studio calls it when it is created, when
its transcript folder changes, after every transcript write, and every 60 minutes. Lowering the retention, or setting
0, previews the deletion and asks before it deletes.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang presets)
**Primary Dependencies**: Qt 6 Core (QDir, QFile, QSaveFile, QJsonDocument) in `mg_qtsupport`; Qt Widgets (QTimer,
QMessageBox) in the GUI
**Storage**: one JSON file per studio session in the transcript folder (MG-179 format version 1)
**Testing**: Qt Test: `test_privacy_payload` (tests/qt) for the store, `test_provider_studio` (tests/gui) for the studio
**Target Platform**: Windows x64 of record; Linux and macOS development platforms (same code, no platform seam)
**Project Type**: desktop application (Qt Widgets) plus its Qt support library
**Performance Goals**: an expiry over 1,000 transcript files finishes well under 1 second (a folder scan and small JSON
files); not measured in this feature
**Constraints**: no network; touches only the transcript folder's own files; `mg_core` unchanged (Qt-free rule holds)
**Scale/Scope**: one studio session file per studio start; typically tens of files

## Constitution Check

- I Native toolchains: no build change, no new dependency. Pass.
- II Local-first, offline, deterministic core: no network, `mg_core` untouched. Pass.
- III Modular engines: change stays in the Qt support store and the studio panel. Pass.
- IV MIDI correctness: no MIDI or musical work touched (FR-008). Pass.
- V Proportionate verification: store unit tests plus one studio flow test per story; no builds or runs now, by the
  lead's instruction (machine at 100%, one combined build later). The run is owed and named in tasks.md. Pass with
  that note.
- VI Honest claims: the note says exactly what was removed, kept and failed. Pass.
- VII Privacy: deleting transcripts on time is the privacy promise itself; nothing is sent. Pass.

Post-design re-check: same result; the design adds no surface beyond the studio's existing transcript group.

## Project Structure

### Documentation (this feature)

```text
specs/4173-mg-4173-studio-transcripts-expire/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/transcript-expiry.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/qt/transcripts.h   TranscriptExpiry, TranscriptStore::planExpiry/expire; purgeExpired kept
src/qt/transcripts.cpp                 file classification, expiry, safe deleteAll/deleteSession, append guard
src/gui/provider_studio.h, .cpp        expiry at creation, folder change, after write, 60-minute timer; confirmed
                                       lowering; note text; test seams (clock, confirmation)
tests/qt/test_privacy_payload.cpp      store cases (US1, US3)
tests/gui/test_provider_studio.cpp     studio cases (US1, US2, US3)
```

**Structure Decision**: existing files only; both tests are already registered by the folder globs in
tests/qt/CMakeLists.txt (qt/test_*.cpp and gui/test_*.cpp), so no CMake change.

## Test regex

`^(test_privacy_payload|test_provider_studio)$`

## Complexity Tracking

None.
