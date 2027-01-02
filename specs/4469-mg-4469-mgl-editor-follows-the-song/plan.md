# Implementation Plan: The MGL editor shows the plan text of the song and branch in the window

**Branch**: `feat/mg-4469-mgl-editor-follows-the-song` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4469-mg-4469-mgl-editor-follows-the-song/spec.md`

## Changed on 2026-12-31

Main got its own way for the branch change (spec.md, "What is on main already"). So the editor doesn't follow the document's signal by itself: the
window's two places that fill it (`switchBranchInteractive`, `afterSongAttached`) call one step, `MglEditorPanel::showStored(text)`. Points 2 and 6 below
hold as written; points 1, 3 and 5 are replaced by this; point 4 holds for one text, the one that a song's own text replaced at opening.

## Summary

The editor remembers which place (song folder and branch) its text belongs to and follows the document's signal for changes. At another place it puts aside text that no song took, then shows the text stored there without the step of typing. The one-time filling after opening a song goes away.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets

**Primary Dependencies**: none new

**Storage**: the song's drafts as today (`mgl.source`); no new key, field or file

**Testing**: CTest; GUI checks offscreen on the studio window with a real song folder

**Target Platform**: Windows x64; Linux x64 and macOS arm64 build the same code

**Project Type**: desktop application over a Qt-free core

**Performance Goals**: one comparison of two short texts per change of the song

**Constraints**: no wording that is sent changes; the branch change itself (`StudioDocument::switchBranch`) stays as it is

**Scale/Scope**: 3 source files, 1 new test file, 1 public page

## Constitution Check

- I, II: the core isn't touched. Pass.
- III: nothing is sent; what "Start from MGL plan" takes is now the text of this branch. Pass.
- IV: no version and no note is written by showing a text. Pass.
- V: each requirement has a check on the person's way and a planted fault. Pass.
- VI, VII: text without a place stays in the window's memory; the hint names the plan text only on the screen. Pass.
- Studio 2.0: typed text is stored on its branch before another one is shown (MG-382). Pass.

After the design: no change, no violation.

## Design

1. **Place** (`src/gui/mgl_editor.*`): song folder and branch id, empty without a song folder. The editor's existing connection to `StudioDocument::changed` (`:236`) first calls `followSong()`. The same place: nothing but the state line, as today (FR-005).
2. **Filling apart from typing**: `fill(text)` sets the text with a mark "filling"; the step that stores typed text (`:240-242`) does nothing while it is set (FR-002). `setPlainText` also empties the editor's own undo steps. Then the leftovers of the text before go: problems, marks, dry run and its revision, first press on Apply, completion list, Apply off, status "No plan checked yet." (FR-004). The check after the short pause runs as after typing.
3. **What is shown**: the stored draft, or nothing (FR-001). A damaged set of drafts refuses the branch change or the opening already today, so the editor has no case of its own for it.
4. **Text without a place**: the step of typing remembers whether the song took the text (no song folder, read-only and refused count as not taken; the answer is thrown away today). `followSong` puts such a text aside for the place where it was typed, or for the new place when there was none. A line and a button under the state line offer it; the button swaps it with the text shown, by the way of typing (FR-006).
5. **Window** (`src/gui/mainwindow.cpp:1915-1916`): the two lines that fill the editor after opening go, because the editor does it itself for every door, and without marking the draft.
6. **Page**: `docs/guides/professional.md`, "Switch branches" and the list "Versions and branches".

The rules for putting text aside are those of MG-4467. The Brief tab holds a brief and the editor a text, so each keeps its few lines; a shared part isn't worth it for two users.

## Same place, other ids

| File | Other id | What to watch |
|---|---|---|
| `src/gui/mgl_editor.cpp` | MG-4351 | `applyPlan` keeps the song's rights; other lines |
| `src/gui/mainwindow.cpp` | MG-4350, MG-4459, MG-4460, MG-4461 | only the two lines in `afterSongAttached` go |
| `docs/guides/professional.md` | MG-4459 to MG-4461 | other sections |
| `src/gui/brief_panel.cpp` | MG-4467 | the pattern; not touched here |

## Project Structure

```text
specs/4469-mg-4469-mgl-editor-follows-the-song/
├── spec.md  plan.md  research.md  quickstart.md  tasks.md
├── contracts/words.md
└── checklists/requirements.md  checklists/plan-text.md

src/gui/mgl_editor.h, src/gui/mgl_editor.cpp, src/gui/mainwindow.cpp
tests/gui/test_mgl_follows_branch.cpp (new), tests/qt/CMakeLists.txt
docs/guides/professional.md
```

No data model: nothing stored changes.

## Complexity Tracking

Nothing to justify.
