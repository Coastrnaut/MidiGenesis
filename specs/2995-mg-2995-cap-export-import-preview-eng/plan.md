# Implementation Plan: Import preview shows the parts' roles and lets the musician choose the lead

**Branch**: `feat/g-audio-export` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2995-mg-2995-cap-export-import-preview-eng/spec.md`

## Summary

A Qt-free model turns the read song into part lines (number, name, notes, role, can be lead) and applies a lead choice to
the song. A dialog shows the lines and the choice and is opened by `MainWindow::importMidiFile` when a person picked the
file. The list in the dialog and the song that opens come from the same function, so they cannot differ.

## Technical Context

**Language/Version**: C++20, MSVC, CMake presets, Qt 6 Widgets for the dialog

**Primary Dependencies**: none new; `analysis::leadLaneByRule` for the suggestion

**Storage**: none; the choice becomes the roles of the opened song

**Testing**: CTest `midi.import_preview_lead` (core) and `gui.import_preview_lead` (offscreen)

**Target Platform**: desktop studio; the model builds everywhere

**Project Type**: desktop application over a Qt-free core

**Performance Goals**: the preview is one pass over the notes

**Constraints**: an import without a choice gives the same song as before; roles are the only thing a choice changes

**Scale/Scope**: one model, one dialog, one call place

## Constitution Check

- I Native toolchains: C++20, CMake and the Windows preset; no platform code. Pass.
- II Local, offline, deterministic core: the model is pure and has no Qt. Pass.
- III Modular engines: the model is in the core (analysis), the dialog in the studio. Pass.
- Scope of the round: no model, no provider, no download, no new dependency, no music of other people. Pass.
- After the design: unchanged, pass.

## Project Structure

```text
specs/2995-mg-2995-cap-export-import-preview-eng/
  spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md  contracts/import-preview.md  checklists/
include/midigenesis/analysis/import_preview.h, src/analysis/import_preview.cpp   part lines, applyLead
src/gui/import_preview_dialog.{h,cpp}                                            the dialog
src/gui/mainwindow.{h,cpp}                                                       shows it before the song is replaced
tests/analysis (check program), tests/gui/test_import_preview.cpp, tests/qt/CMakeLists.txt
```

**Structure Decision**: a model in the core and a thin dialog, as the other studio dialogs are built.

## Complexity Tracking

None.
