# Implementation Plan: A text typed without a song isn't lost at the close (MG-5019)

**Branch**: `feat/mg-5019-text-without-song` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

## Summary

The close already asks the window which texts only it holds (MG-4942), but the answer without a song was "none". It now names them, and the files
go into a folder beside the recovery copy. Writing, the question, the key rule and the behaviour at a sign-out are MG-4942's. New is one entry in the
settings, with which the next start names what a sign-out kept.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: Qt 6 Widgets

**Storage**: one text file per text in `unsaved-texts`; one settings entry per window under `texts/keptAtSessionEnd` until the next start

**Testing**: Qt Test, offscreen, the studio window without a song

**Target Platform**: Windows x64; Linux and macOS as development platforms

**Project Type**: desktop application

**Performance Goals**: no visible delay at the close

**Constraints**: nothing is sent; no existing file is replaced; no access key on the disk

**Scale/Scope**: one place in the window

## Constitution Check

- Platforms: files go through the existing safe-write function. Pass.
- Core without Qt: no change in `mg_core`. Pass.
- Offline default: nothing is sent. Pass.
- Privacy: the file stays on this computer, and a text with an access key isn't written. Pass.
- Evidence: a test and a planted fault for each repair. Pass.

Checked again after the design: no change.

## Project Structure

### Documentation (this feature)

```text
specs/5019-mg-5019-text-without-song/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/messages.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/mainwindow.h, src/gui/mainwindow.cpp         # texts without a song, their folder, the sentences, the next start
tests/gui/test_mg5019_text_without_song.cpp          # the studio window
docs/guides/professional.md                          # where such a text is
```

**Structure Decision**: The existing folders; one new test file.

## Complexity Tracking

No violations.
