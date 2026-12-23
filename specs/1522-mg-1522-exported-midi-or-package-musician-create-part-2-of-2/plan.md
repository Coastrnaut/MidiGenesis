# Implementation Plan: Guided export with the keyboard alone (MG-1522)

**Branch**: `feat/r7-g092-export` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A studio test drives the guided export dialog (MG-524) with key events only, walks the Tab order over its 14 focusable
controls, runs the studio's accessible naming scan (`namingDefects`, MG-529) over it, and plants two contrasts. The
dialog changes only if the test finds a defect.

## Technical Context

**Language/Version**: C++20 (MSVC); Qt 6 Widgets and QtTest
**Primary Dependencies**: mg_gui (ExportAssistantDialog, accessible_naming), mg_core (export assistant)
**Storage**: a temporary folder for the written files
**Testing**: `tests/gui/test_export_dialog_keyboard.cpp` in `mg_studio_tests` (offscreen), registered as
`backlog.cap_0173.ac01_export_dialog_keyboard_only`
**Target Platform**: Windows x64 primary; Linux/macOS dev
**Constraints**: offscreen, no audio device, no provider; exported bytes unchanged
**Scale/Scope**: one test file, one CMake registration

## Constitution Check

- Qt-free core: nothing added to mg_core. PASS
- Offline: no provider; no audio device. PASS
- Accessibility (Round 3 rules: accessible keyboard equivalent): this feature proves it for the dialog. PASS
- Spec Kit: full workflow. PASS

## Project Structure

```text
tests/gui/test_export_dialog_keyboard.cpp   new
tests/qt/CMakeLists.txt                     + ledger-name registration (offscreen, TIMEOUT 300)
src/gui/export_assistant_dialog.cpp         only if the test finds a defect
```

No new window, dialog, panel or control, so the IA catalogue, capability map and panel reference are unchanged.
