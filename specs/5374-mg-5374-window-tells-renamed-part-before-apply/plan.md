# Implementation Plan: The studio says before a plan is applied that a renamed part gets new notes

**Branch**: `feat/mg-5371-5375` | **Date**: 2026-12-30 | **Spec**: [spec.md](spec.md)

## Summary

The rule of MG-5373 gives the missing and the new names. One sentence made from them stands as the first line of the preview in the MGL window, and in a text line under the plan field of the workbench.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets; the sentence is made without Qt

**Primary Dependencies**: `midigenesis/mgl/renamed_parts.h` (MG-5373)

**Storage**: none

**Testing**: an offscreen window test with a planted song; the text is read through the widget and through the accessibility interface

**Target Platform**: Windows x64, Linux x64, macOS arm64

**Project Type**: desktop studio

**Performance Goals**: the workbench reads the plan text a moment after the last key, as the MGL window does

**Constraints**: no change to the song, its versions, the plan text or the buttons; plain text only

**Scale/Scope**: two windows, one new line of text

## Constitution Check

- Qt stays out of the core: the sentence is made in the core, the windows only show it. Pass.
- Proportionate, honest verification: the text that a person sees is read from the real panels. Pass.
- Local first: no provider. Pass.
- After the design: the same.

## Project Structure

```text
include/midigenesis/mgl/renamed_parts.h   renamedPartsNotice: the sentence for the studio
src/mgl/renamed_parts.cpp
src/gui/mgl_editor.cpp                    the line in front of the preview (dry run, and the fresh preview of a refused Apply)
src/gui/composer_workbench.h, .cpp        the line under the plan field, renewed when the text or the song changes
tests/gui/test_mgl_editor.cpp, tests/gui/test_composer_workbench.cpp, tests/qt/CMakeLists.txt   the tests
```

## Order

After MG-5373. Tests first, then the sentence, then the two windows.

## Complexity Tracking

None.
