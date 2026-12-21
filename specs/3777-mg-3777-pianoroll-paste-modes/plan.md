# Implementation Plan: Piano roll paste modes (merge, replace, insert)

**Branch**: `feat/g-pianoroll-2` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

Two edit kinds are appended to the layered roll's note edit (`pianoroll/edit`): PasteReplace (targets = the notes
removed from the span, creations = the pasted notes) and PasteInsert (targets = the notes moved later by `deltaTick`,
creations = the pasted notes). Either may have no targets. validateEdit checks the creations as for a Create edit and
the targets as for Delete / Move (scope, ownership, track and note locks, range); applyEdit applies both parts on the
song or nothing. The clipboard (`pianoroll/clipboard`) gets `PasteMode` and a `pasteEdit` overload taking it: merge
is today's Create edit; replace and insert collect the target-track notes of the span from the song. Because each paste
is still one NoteEdit through the edit sink, the GUI applies it as one StudioDocument step (one undo). The roll keeps a
paste mode (view state), Ctrl+Alt+V cycles it, and the status and accessible description name it.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets for the roll

**Primary Dependencies**: MG-422 clipboard and mapping, MG-413/414 edit scope and validated edits, StudioDocument undo

**Storage**: none (the mode is view state)

**Testing**: `backlog.cap_0198.ac03_paste_modes_and_undo` (Qt-free: the three modes on a planted song, locks, range,
empty span, one UndoHistory step restores byte-identically); slot `pasteModes` in the studio roll test (Ctrl+Alt+V,
Ctrl+V in replace, one document undo)

**Target Platform**: all; Windows x64 record

**Project Type**: desktop application with Qt-free core

**Performance Goals**: one pass over the target tracks per paste

**Constraints**: mg_core Qt-free; old edit kinds unchanged (enum values appended); one edit per paste

**Scale/Scope**: up to kMaxEditTargets targets and creations each

## Constitution Check

- I (Qt-free core): edit kinds and paste construction in mg_core. Pass.
- II (deterministic): same song, clipboard, bar and mode give the same edit. Pass.
- IV (MIDI correctness): range and lock checks before any change; all-or-nothing. Pass.
- V (verification): planted song checked per mode and through one undo. Pass.
- Studio 2.0 rules: one validated transaction through the single edit sink; locks enforced. Pass.

Re-checked after design: no violation.

## Project Structure

```text
include/midigenesis/pianoroll/edit.h, src/pianoroll/edit.cpp            # PasteReplace, PasteInsert
include/midigenesis/pianoroll/clipboard.h, src/pianoroll/clipboard.cpp  # PasteMode, pasteEdit(mode)
src/gui/pianoroll_raster.h/.cpp                                          # mode, Ctrl+Alt+V, Ctrl+V in mode
src/gui/pianoroll_edit.cpp                                               # visibility check counts creations
tests/core_standalone/pianoroll_paste_modes_check.cpp, tests/pianoroll.cmake
tests/gui/test_layered_roll_interact.cpp                                 # slot pasteModes
```

**Structure Decision**: extend the existing edit and clipboard modules; no new module.

## Complexity Tracking

None.
