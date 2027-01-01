# Implementation Plan: The Brief panel follows the branch and the song in front (MG-4942)

**Branch**: `feat/mg-4942-brief-follows-branch` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

The Brief panel can already load the brief of the document; it is asked to do so after every switch of branch and every opening, and it empties when
there is none. It also knows whether the person typed something that the song doesn't have. The window uses that, and the same question to the plan
editor, to keep such a text in a named file with the helper of MG-4767, before a switch and before the
window closes. The panel keeps the loaded brief and changes only what the person changed. The check for access keys is MG-4498's (`composer::looksLikeKey`), whose branch is merged.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: Qt 6 Widgets

**Storage**: the song folder, unchanged; one text file per text that would otherwise be lost

**Testing**: Qt Test, offscreen, the studio window on a temporary song folder

**Target Platform**: Windows x64; Linux and macOS as development platforms

**Project Type**: desktop application

**Performance Goals**: no visible delay: one text is read from memory per switch or opening

**Constraints**: showing stores nothing; nothing is sent; no existing file is replaced

**Scale/Scope**: one panel, two places in the window (after opening, on a switch), one line in the shell (after New song)

## Constitution Check

- Platforms: files go through the existing safe-write function. Pass.
- Core without Qt: no change in `mg_core`. Pass.
- Offline default: nothing is sent. Pass.
- One durable song service, no overwriting: this repairs a case in which a draft was replaced unseen. Pass.
- Evidence: a test and a planted fault for each repair. Pass.

Checked again after the design: no change.

## Project Structure

### Documentation (this feature)

```text
specs/4942-mg-4942-brief-follows-branch/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/kept-texts.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/gui/brief_panel.h, src/gui/brief_panel.cpp        # shows the stored brief or none; typed text the song doesn't have; an unreadable brief
src/gui/mainwindow.h, src/gui/mainwindow.cpp          # after opening and on a switch; the file for a text (shared with MG-4767)
src/gui/studio_shell.cpp                              # after New song; the panel's way to keep an unreadable brief
src/gui/mgl_editor.h, src/gui/mgl_editor.cpp          # says that a typed plan text isn't stored
src/gui/document.h, src/gui/document.cpp              # the draft typed in a read-only song
tests/gui/test_mg4942_brief_follows_branch.cpp        # the studio window
```

**Structure Decision**: The existing folders; one new test file.

## Complexity Tracking

No violations.
