# Implementation Plan: A composed song goes only into the song it was made for

**Branch**: `feat/mg-4802-paid-answers-kept` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `/specs/4843-mg-4843-composed-song-for-its-song/spec.md`

## Summary

`startComposeJob` is the one path of every Compose. It takes a note of the open song (the document's song number, folder, branch, revision token) and its title. The handler at the end of the job compares the note with the song that is open. A difference goes the way of a refused song (MG-3935): the composed song is kept and named. "Use the composed song" gets a menu entry, so the classic layout can keep songs too.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets

**Primary Dependencies**: `StudioDocument` (revision token, branch id, workspace folder); `NotificationHub`

**Storage**: none new

**Testing**: QtTest offscreen through the window; jobs held by a flag

**Target Platform**: Windows x64 of record; Linux and macOS development builds

**Project Type**: desktop application

**Performance Goals**: one comparison of four values per Compose

**Constraints**: MG-4441 edits the callers of `startComposeJob`; its signature stays compatible with them

**Scale/Scope**: `src/gui/mainwindow.*`, one accessor in `src/gui/document.h`, one menu entry

## Constitution Check

- II Local-first core: no core change. Pass.
- III Consent: nothing is sent, nothing is resent. Pass.
- V Focused verification: each case through the window, with a planted fault. Pass.
- Studio 2.0, stale results refused: the composed song follows the rule of the other results (variations, AI verbs). Pass.

Re-checked after the design: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/4843-mg-4843-composed-song-for-its-song/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/kept-song.md
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/document.h                       # openedSong(): the number of the song opened
src/gui/mainwindow.h, mainwindow.cpp     # ComposePlace, the comparison, the kept song in both layouts, the menu entry
src/shell/levels.cpp, palette.cpp        # the entry's level and search words
resources/ux/ia-catalogue.json           # its row
tests/gui/test_mg4843_song_for_its_song.cpp
tests/gui/test_song_not_replaced.cpp     # the classic layout now keeps the song
```

**Structure Decision**: the existing studio window; no new class.

## Complexity Tracking

None.
