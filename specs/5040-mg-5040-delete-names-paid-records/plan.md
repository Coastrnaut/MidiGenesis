# Implementation Plan: "Delete all records" names the records of Claude requests that stay

**Branch**: `feat/mg-5040-delete-names-paid-records` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5040-mg-5040-delete-names-paid-records/spec.md`

## Summary

One function looks at the song's two folders in the application data folder and returns the ones that hold records. The transcripts window shows a label from it, and adds one sentence to the question and to the result. It reads names of files only, and writes nothing.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), Qt 6

**Primary Dependencies**: `TranscriptControlsDialog` (MG-492, MG-4207), `verbApiFolder` (MG-4716), `projectKey` and `forgetSongTitle` (MG-4776)

**Storage**: none new; two existing folders are looked at

**Testing**: CTest `test_transcript_controls` and `test_mg4207_session_record` (offscreen)

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64

**Project Type**: desktop application with a Qt-free core

**Performance Goals**: none; the look stops at the first file found

**Constraints**: offline; reads no file content; tests use only their own temporary folder

**Scale/Scope**: `src/gui/transcript_controls.cpp/.h`, one call in `src/gui/mainwindow.cpp`, the privacy guide

## Constitution Check

- I Native toolchains: standard library and Qt only. Pass.
- II Local-first, Qt-free core: no connection; the core isn't touched. Pass.
- III Modular; recorded work is kept: the records stay. Pass.
- IV MIDI: not touched. Pass.
- V Verification: each requirement has a test or a reading task; today's behaviour is planted and must go red. Pass.
- VI, VII: no musical or quality claim. Pass.

Checked again after the design: no change.

## Design by requirement

- **FR-001, FR-002, FR-003** `recordsOutsideSong` returns the two folders and whether answers are kept; the label `transcriptOutsideLabel` shows the sentences of [the contract](contracts/texts.md).
- **FR-004, FR-005** `deleteRecords` adds one sentence to the question and to the result when a folder is there.
- **FR-006** No folder: the label is hidden and no sentence is added.
- **FR-007** The function only looks. `forgetSongTitle` (MG-4776) stays the only change in these folders.
- **FR-008** Plain text label with an accessible name, selectable by mouse and keyboard.
- **FR-009** The button's accessible description and both places in `docs/guides/privacy-security.md`.
- **FR-010** The sentences take only the two paths.

## Project Structure

### Documentation (this feature)

```text
specs/5040-mg-5040-delete-names-paid-records/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/texts.md
└── checklists/
```

### Source Code (repository root)

```text
src/gui/transcript_controls.h, src/gui/transcript_controls.cpp
src/gui/mainwindow.cpp
docs/guides/privacy-security.md
tests/gui/test_transcript_controls.cpp, tests/gui/test_mg4207_session_record.cpp
```

**Structure Decision**: the function stands beside the window that uses it; no new file.

## Complexity Tracking

No violation.
